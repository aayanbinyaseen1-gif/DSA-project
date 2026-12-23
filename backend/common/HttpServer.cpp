#include "HttpServer.h"
#include <iostream>
#include <sstream>
#include <cstring>
#include <cctype>
#include <cstdlib>
#include <exception>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET SocketHandle;
    #define CLOSE_SOCKET closesocket
#else
    #include <sys/socket.h>
    #include <sys/time.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <csignal>
    typedef int SocketHandle;
    #define INVALID_SOCKET (-1)
    #define CLOSE_SOCKET close
#endif

using std::string;

static int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

// "Chicken%20karahi+tray" -> "Chicken karahi tray"
static string urlDecode(const string& text) {
    string out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '+') {
            out += ' ';
        } else if (text[i] == '%' && i + 2 < text.size()) {
            out += (char)(hexValue(text[i + 1]) * 16 + hexValue(text[i + 2]));
            i += 2;
        } else {
            out += text[i];
        }
    }
    return out;
}

// "a=1&b=two" -> params["a"] = "1", params["b"] = "two"
static void parseParams(const string& text, std::map<string, string>& params) {
    std::stringstream stream(text);
    string pair;
    while (std::getline(stream, pair, '&')) {
        if (pair.empty()) continue;
        size_t eq = pair.find('=');
        if (eq == string::npos) params[urlDecode(pair)] = "";
        else params[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
    }
}

static string statusText(int code) {
    if (code == 200) return "OK";
    if (code == 400) return "Bad Request";
    if (code == 404) return "Not Found";
    return "Internal Server Error";
}

static void sendAll(SocketHandle client, const string& data) {
    size_t sent = 0;
    while (sent < data.size()) {
        int n = send(client, data.c_str() + sent, (int)(data.size() - sent), 0);
        if (n <= 0) return;
        sent += n;
    }
}

// Browsers sometimes open a spare connection and send nothing on it.
// We serve one client at a time, so without a time limit that silent
// connection would block everyone else.
static void setTimeLimit(SocketHandle client, int milliseconds) {
#ifdef _WIN32
    DWORD limit = milliseconds;
#else
    timeval limit;
    limit.tv_sec = milliseconds / 1000;
    limit.tv_usec = (milliseconds % 1000) * 1000;
#endif
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&limit, sizeof(limit));
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, (const char*)&limit, sizeof(limit));
}

static void handleClient(SocketHandle client, RequestHandler handler) {
    string raw;
    char buffer[4096];

    // 1. Read until the end of the headers ("\r\n\r\n")
    size_t headerEnd;
    while ((headerEnd = raw.find("\r\n\r\n")) == string::npos) {
        int n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0 || raw.size() > 1000000) return;
        raw.append(buffer, n);
    }

    // 2. Find Content-Length so we know how much body to read
    string headers = raw.substr(0, headerEnd);
    string lower = headers;
    for (size_t i = 0; i < lower.size(); i++) lower[i] = (char)std::tolower((unsigned char)lower[i]);

    size_t contentLength = 0;
    size_t pos = lower.find("content-length:");
    if (pos != string::npos) {
        int length = std::atoi(lower.c_str() + pos + 15);
        if (length < 0 || length > 1000000) return;   // no form here is that big
        contentLength = (size_t)length;
    }

    string body = raw.substr(headerEnd + 4);
    while (body.size() < contentLength) {
        int n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) return;   // the form data never fully arrived: ignore it
        body.append(buffer, n);
    }

    // 3. First line looks like: "GET /api/state?x=1 HTTP/1.1"
    HttpRequest request;
    std::istringstream firstLine(headers.substr(0, headers.find("\r\n")));
    string target;
    firstLine >> request.method >> target;

    size_t question = target.find('?');
    if (question == string::npos) {
        request.path = target;
    } else {
        request.path = target.substr(0, question);
        parseParams(target.substr(question + 1), request.params);
    }
    request.path = urlDecode(request.path);
    parseParams(body, request.params);   // form data sent with POST

    // 4. Let main.cpp decide what to answer
    //    If something unexpected goes wrong, report it and keep the server running.
    HttpResponse response;
    try {
        response = handler(request);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        response = HttpResponse();
        response.status = 500;
        response.body = "{\"ok\":false,\"message\":\"Something went wrong on the server.\",\"field\":\"\"}";
    }

    std::ostringstream out;
    out << "HTTP/1.1 " << response.status << " " << statusText(response.status) << "\r\n"
        << "Content-Type: " << response.contentType << "\r\n"
        << "Content-Length: " << response.body.size() << "\r\n"
        << "Cache-Control: no-store\r\n"
        << "Connection: close\r\n\r\n"
        << response.body;
    sendAll(client, out.str());
}

bool startServer(int port, RequestHandler handler) {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return false;
#else
    signal(SIGPIPE, SIG_IGN);   // don't crash if the browser closes early
#endif

    SocketHandle server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) return false;

    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    sockaddr_in address;
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // only this computer
    address.sin_port = htons((unsigned short)port);

    if (bind(server, (sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Could not use port " << port << ". Is the server already running?\n";
        return false;
    }
    if (listen(server, 16) < 0) return false;

    std::cout << "\n  Smart Food Rescue server is running.\n"
              << "  Open  http://localhost:" << port << "  in your browser.\n"
              << "  Press Ctrl+C to stop.\n" << std::endl;

    // Handle one browser request at a time, forever.
    while (true) {
        SocketHandle client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;
        setTimeLimit(client, 500);   // give up after half a second of silence
        handleClient(client, handler);
        CLOSE_SOCKET(client);
    }
    return true;
}
