#import <Foundation/Foundation.h>
#include "dm.hpp"
#include <cctype>
#include <dispatch/dispatch.h>

namespace dump {

std::string version() {
    @autoreleasepool {
        auto url = [NSURL URLWithString:@"https://setup.rbxcdn.com/mac/version"]; // thanks to https://github.com/matthewdean/roblox-web-apis <3
        auto config = [NSURLSessionConfiguration ephemeralSessionConfiguration];
        config.URLCache = nil;
        config.requestCachePolicy = NSURLRequestReloadIgnoringLocalCacheData;

        auto session = [NSURLSession sessionWithConfiguration:config];
        auto done = dispatch_semaphore_create(0);
        __block NSData* data = nil;

        auto request = [session dataTaskWithURL:url completionHandler:^(NSData* result, NSURLResponse*, NSError*) {
            data = result;
            dispatch_semaphore_signal(done);
        }];

        [request resume];
        auto timeout = dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_SEC);
        auto timedOut = dispatch_semaphore_wait(done, timeout);
        [session finishTasksAndInvalidate];

        if (timedOut)
            throw std::runtime_error("couldn't find");
        if (!data)
            throw std::runtime_error("couldn't find");

        auto text = [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding];
        if (!text)
            throw std::runtime_error("couldn't find");

        std::string out([text UTF8String]);
        while (!out.empty() && std::isspace(static_cast<unsigned char>(out.back())))
            out.pop_back();

        if (out.rfind("version-", 0) != 0)
            throw std::runtime_error("couldn't find");

        return out;
    }
}

}
