#include <winsock2.h>
#include "dm.hpp"
#include <httplib.h>

// used backend/src/exps/executor/src/network/http.cpp as a base

namespace script {
namespace http {

namespace {

struct Location {
    std::string base;
    std::string path;
};

static bool location(const std::string& url, Location& out) {
    if (url.empty())
        return false;

    auto scheme = url.find("://");
    std::string prefix = "http";
    std::string rest = url;

    if (scheme != std::string::npos) {
        prefix = url.substr(0, scheme);
        rest = url.substr(scheme + 3);
    }

    if (prefix != "http" && prefix != "https")
        return false;

    auto slash = rest.find('/');
    auto host = slash == std::string::npos ? rest : rest.substr(0, slash);
    auto path = slash == std::string::npos ? std::string("/") : rest.substr(slash);

    if (host.empty())
        return false;

    out.base = prefix + "://" + host;
    out.path = std::move(path);
    return true;
}

}

Response request(const Request& options) {
    return request(options.method, options.url, options.headers, options.body);
}

Response request(const std::string& method, const std::string& url, const std::map<std::string, std::string>& headers, const std::string& body) {
    Response result;

    Location target;
    if (!location(url, target))
        return result;

    auto verb = method.empty() ? std::string("GET") : method;
    httplib::Headers list;
    std::string type = "application/json";

    for (const auto& [key, value] : headers) {
        if (key.empty())
            continue;

        if (_stricmp(key.c_str(), "Content-Type") == 0) {
            type = value;
            continue;
        }

        list.emplace(key, value);
    }

    httplib::Client client(target.base);
    client.set_default_headers(list);
    client.set_follow_location(true);
    client.set_connection_timeout(5);
    client.set_read_timeout(5);
    client.set_write_timeout(5);

    httplib::Result response;

    if (verb == "GET")
        response = client.Get(target.path);
    else if (verb == "HEAD")
        response = client.Head(target.path);
    else if (verb == "POST")
        response = client.Post(target.path, body, type);
    else if (verb == "PUT")
        response = client.Put(target.path, body, type);
    else if (verb == "PATCH")
        response = client.Patch(target.path, body, type);
    else if (verb == "DELETE")
        response = client.Delete(target.path);
    else
        return result;

    if (!response) {
        result.message = httplib::to_string(response.error());
        return result;
    }

    result.status = response->status;
    result.ok = result.status >= 200 && result.status < 300;
    result.message = httplib::status_message(result.status);
    result.body = response->body;

    for (const auto& [key, value] : response->headers)
        result.headers[key] = value;

    return result;
}

}
}
