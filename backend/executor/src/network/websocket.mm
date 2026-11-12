#include "dm.hpp"
#import <Foundation/Foundation.h>
#include <map>
#include <mutex>

namespace {

std::mutex lock;
int next = 1;
std::vector<script::websocket::Event> pending;
std::map<int, NSURLSessionWebSocketTask*> sockets;

void event(int id, const char* type, const std::string& data = {}) {
    std::lock_guard<std::mutex> guard(lock);
    if ((std::string(type) == "close" || std::string(type) == "error") && !sockets.erase(id))
        return;

    pending.push_back({id, type, data});
}

}

@interface SocketDelegate : NSObject <NSURLSessionWebSocketDelegate>
@end

@implementation SocketDelegate
- (void)URLSession:(NSURLSession*)session webSocketTask:(NSURLSessionWebSocketTask*)task didOpenWithProtocol:(NSString*)protocol {
    event(static_cast<int>(task.taskDescription.intValue), "open");
}

- (void)URLSession:(NSURLSession*)session webSocketTask:(NSURLSessionWebSocketTask*)task didCloseWithCode:(NSURLSessionWebSocketCloseCode)code reason:(NSData*)reason {
    event(static_cast<int>(task.taskDescription.intValue), "close");
}

- (void)URLSession:(NSURLSession*)session task:(NSURLSessionTask*)task didCompleteWithError:(NSError*)error {
    if (error)
        event(static_cast<int>(task.taskDescription.intValue), "error", error.localizedDescription.UTF8String ?: "error");
}
@end

namespace {

void receive(int id, NSURLSessionWebSocketTask* socket) {
    [socket receiveMessageWithCompletionHandler:^(NSURLSessionWebSocketMessage* message, NSError* error) {
        if (error)
            return;

        NSData* bytes = message.type == NSURLSessionWebSocketMessageTypeData ? message.data : [message.string dataUsingEncoding:NSUTF8StringEncoding];
        event(id, "message", bytes.length ? std::string(static_cast<const char*>(bytes.bytes), bytes.length) : std::string{});
        receive(id, socket);
    }];
}

}

namespace script::websocket {

int connect(const std::string& url) {
    @autoreleasepool {
        NSString* text = [[NSString alloc] initWithBytes:url.data() length:url.size() encoding:NSUTF8StringEncoding];
        NSURL* address = [NSURL URLWithString:text];
        if (!address || !([address.scheme isEqualToString:@"ws"] || [address.scheme isEqualToString:@"wss"]))
            return 0;

        static SocketDelegate* delegate = [SocketDelegate new];
        static NSURLSession* session = [NSURLSession sessionWithConfiguration:[NSURLSessionConfiguration ephemeralSessionConfiguration] delegate:delegate delegateQueue:nil];
        NSURLSessionWebSocketTask* socket = [session webSocketTaskWithURL:address];
        if (!socket)
            return 0;

        int id;
        {
            std::lock_guard<std::mutex> guard(lock);
            id = next++;
            sockets[id] = socket;
        }

        socket.taskDescription = [NSString stringWithFormat:@"%d", id];
        [socket resume];
        receive(id, socket);

        return id;
    }
}

bool send(int id, const std::string& data) {
    @autoreleasepool {
        NSURLSessionWebSocketTask* socket;
        {
            std::lock_guard<std::mutex> guard(lock);
            auto found = sockets.find(id);
            if (found == sockets.end())
                return false;
            socket = found->second;
        }

        NSString* text = [[NSString alloc] initWithBytes:data.data() length:data.size() encoding:NSUTF8StringEncoding];
        NSURLSessionWebSocketMessage* message;
        if (text)
            message = [[NSURLSessionWebSocketMessage alloc] initWithString:text];
        else
            message = [[NSURLSessionWebSocketMessage alloc] initWithData:[NSData dataWithBytes:data.data() length:data.size()]];

        [socket sendMessage:message completionHandler:^(NSError* error) {
            if (error)
                event(id, "error", error.localizedDescription.UTF8String ?: "error");
        }];

        return true;
    }
}

void close(int id) {
    std::lock_guard<std::mutex> guard(lock);
    auto found = sockets.find(id);
    if (found == sockets.end())
        return;

    [found->second cancelWithCloseCode:NSURLSessionWebSocketCloseCodeNormalClosure reason:nil];
    sockets.erase(found);
}

bool active() {
    std::lock_guard<std::mutex> guard(lock);
    return !sockets.empty() || !pending.empty();
}

std::vector<Event> events() {
    std::lock_guard<std::mutex> guard(lock);
    std::vector<Event> out;
    out.swap(pending);

    return out;
}

}
