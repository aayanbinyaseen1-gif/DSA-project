// =============================================================
//  Smart Food Rescue & Donation Distribution System
//  Entry point: starts the server and connects each web address
//  ("route") to a function of FoodRescueSystem.
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include "FoodRescueSystem.h"
#include "HttpServer.h"
#include "Json.h"

using std::string;

FoodRescueSystem foodSystem;
string frontendFolder = "frontend";

// ---------- reading request parameters ----------

string textParam(const HttpRequest& req, const string& key) {
    std::map<string, string>::const_iterator it = req.params.find(key);
    return (it == req.params.end()) ? "" : it->second;
}

int numberParam(const HttpRequest& req, const string& key) {
    string value = textParam(req, key);
    // Only whole numbers count: "", "12abc", "2.5" and "-3" all give -1,
    // which every function rejects.
    if (value.empty() || value.size() > 9) return -1;
    for (size_t i = 0; i < value.size(); i++) {
        if (value[i] < '0' || value[i] > '9') return -1;
    }
    return std::atoi(value.c_str());
}

string resultJson(const Result& result) {
    return "{\"ok\":" + jsonBool(result.ok) + ",\"message\":" + jsonText(result.message) +
           ",\"field\":" + jsonText(result.field) + "}";
}

// ---------- static files (index.html, style.css, app.js) ----------

string contentTypeFor(const string& path) {
    size_t dot = path.rfind('.');
    string ext = (dot == string::npos) ? "" : path.substr(dot);
    if (ext == ".html") return "text/html; charset=utf-8";
    if (ext == ".css") return "text/css; charset=utf-8";
    if (ext == ".js") return "application/javascript; charset=utf-8";
    if (ext == ".svg") return "image/svg+xml";
    if (ext == ".png") return "image/png";
    if (ext == ".ico") return "image/x-icon";
    return "text/plain; charset=utf-8";
}

bool readFile(const string& path, string& contents) {
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file) return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    contents = buffer.str();
    return true;
}

void serveFile(string path, HttpResponse& res) {
    if (path == "/") path = "/index.html";
    if (path.empty() || path[0] != '/' || path.find("..") != string::npos) {   // don't allow leaving the folder
        res.status = 400;
        res.body = "Bad path";
        return;
    }
    if (readFile(frontendFolder + path, res.body)) {
        res.contentType = contentTypeFor(path);
    } else {
        res.status = 404;
        res.contentType = "text/plain; charset=utf-8";
        res.body = "Not found: " + path;
    }
}

// ---------- the router ----------

HttpResponse handleRequest(const HttpRequest& req) {
    HttpResponse res;
    const string& p = req.path;
    bool post = (req.method == "POST");

    if (p == "/api/state") {
        res.body = foodSystem.stateJson();
    } else if (p == "/api/inventory") {
        res.body = foodSystem.sortedInventoryJson(textParam(req, "sort"));
    } else if (p == "/api/route") {
        res.body = foodSystem.routeJson(numberParam(req, "from"), numberParam(req, "to"));
    } else if (p == "/api/lookup") {
        res.body = foodSystem.lookupJson(textParam(req, "table"), numberParam(req, "id"));
    } else if (p == "/api/donors" && post) {
        res.body = resultJson(foodSystem.addDonor(textParam(req, "name"), textParam(req, "type"),
                                                  numberParam(req, "location")));
    } else if (p == "/api/organizations" && post) {
        res.body = resultJson(foodSystem.addOrganization(textParam(req, "name"), textParam(req, "type"),
                                                         numberParam(req, "location"), numberParam(req, "people")));
    } else if (p == "/api/donations" && post) {
        res.body = resultJson(foodSystem.addDonation(numberParam(req, "donorId"), textParam(req, "name"),
                                                     textParam(req, "category"), numberParam(req, "quantity"),
                                                     numberParam(req, "expiresIn")));
    } else if (p == "/api/requests" && post) {
        res.body = resultJson(foodSystem.addRequest(numberParam(req, "orgId"), textParam(req, "category"),
                                                    numberParam(req, "quantity")));
    } else if (p == "/api/ticket" && post) {
        res.body = resultJson(foodSystem.issueTicket());
    } else if (p == "/api/ticket-all" && post) {
        res.body = resultJson(foodSystem.issueAllTickets());
    } else if (p == "/api/process" && post) {
        res.body = resultJson(foodSystem.processNextRequest());
    } else if (p == "/api/process-all" && post) {
        res.body = resultJson(foodSystem.processAllRequests());
    } else if (p == "/api/next-day" && post) {
        res.body = resultJson(foodSystem.advanceDay());
    } else if (p == "/api/reset" && post) {
        foodSystem.reset();
        res.body = resultJson(Result(true, "Everything was reset to the sample data."));
    } else if (p.compare(0, 5, "/api/") == 0) {
        res.status = 404;
        res.body = "{\"ok\":false,\"message\":\"Unknown API route.\"}";
    } else {
        serveFile(p, res);
    }
    return res;
}

int main(int argc, char* argv[]) {
    int port = 8080;
    if (argc > 1) {
        string text = argv[1];
        bool digits = !text.empty() && text.size() <= 5 && text.find_first_not_of("0123456789") == string::npos;
        port = digits ? std::atoi(text.c_str()) : 0;
        if (port < 1 || port > 65535) {
            std::cerr << "The port must be a whole number from 1 to 65535, such as 8080.\n";
            return 1;
        }
    }

    // Works whether you run it from the project folder, backend/ or backend/common/
    string test;
    if (!readFile(frontendFolder + "/index.html", test)) frontendFolder = "../frontend";
    if (!readFile(frontendFolder + "/index.html", test)) frontendFolder = "../../frontend";

    if (!startServer(port, handleRequest)) {
        std::cerr << "Server failed to start.\n";
        return 1;
    }
    return 0;
}
