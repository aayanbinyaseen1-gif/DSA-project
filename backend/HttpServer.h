#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <string>
#include <map>

// A very small HTTP server, just enough for the browser UI to talk
// to our C++ code. You don't need to understand this file for the
// DSA part of the project.

struct HttpRequest {
    std::string method;                           // "GET" or "POST"
    std::string path;                             // e.g. "/api/state"
    std::map<std::string, std::string> params;    // from ?a=1&b=2 and the form body
};

struct HttpResponse {
    int status;
    std::string contentType;
    std::string body;
    HttpResponse() : status(200), contentType("application/json; charset=utf-8") {}
};

typedef HttpResponse (*RequestHandler)(const HttpRequest&);

// Listens on localhost:port forever. Returns false if it could not start.
bool startServer(int port, RequestHandler handler);

#endif
