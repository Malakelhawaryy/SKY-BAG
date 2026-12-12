#include "WebServer.h"
#include "core/BaggageControlSystem.h"
#include "core/RoutingStrategy.h"

#include <winsock2.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <thread>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

namespace skybag {

WebServer::WebServer(int port, std::string webRoot)
    : port_(port), webRoot_(std::move(webRoot)) {}

std::string WebServer::jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (unsigned char c : s) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

std::string WebServer::extractJsonString(const std::string& json, const std::string& key, const std::string& def) {
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return def;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return def;
    pos = json.find('\"', pos + 1);
    if (pos == std::string::npos) return def;
    pos++;
    std::string val;
    while (pos < json.size() && json[pos] != '\"') {
        if (json[pos] == '\\' && pos + 1 < json.size()) {
            pos++;
            if (json[pos] == 'n') val += '\n';
            else if (json[pos] == 't') val += '\t';
            else val += json[pos];
        } else {
            val += json[pos];
        }
        pos++;
    }
    return val;
}

double WebServer::extractJsonDouble(const std::string& json, const std::string& key, double def) {
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return def;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return def;
    pos++;
    while (pos < json.size() && (std::isspace(static_cast<unsigned char>(json[pos])) || json[pos] == '\"')) {
        pos++;
    }
    try {
        return std::stod(json.substr(pos));
    } catch (...) {
        return def;
    }
}

bool WebServer::extractJsonBool(const std::string& json, const std::string& key, bool def) {
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return def;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return def;
    pos++;
    while (pos < json.size() && std::isspace(static_cast<unsigned char>(json[pos]))) {
        pos++;
    }
    if (json.compare(pos, 4, "true") == 0) return true;
    if (json.compare(pos, 5, "false") == 0) return false;
    return def;
}

std::string WebServer::contentTypeForPath(const std::string& path) {
    auto endsWith = [&](const std::string& ext) {
        return path.size() >= ext.size() &&
               path.compare(path.size() - ext.size(), ext.size(), ext) == 0;
    };
    if (endsWith(".html")) return "text/html; charset=utf-8";
    if (endsWith(".css"))  return "text/css; charset=utf-8";
    if (endsWith(".js"))   return "application/javascript; charset=utf-8";
    if (endsWith(".svg"))  return "image/svg+xml";
    if (endsWith(".json")) return "application/json; charset=utf-8";
    return "text/plain; charset=utf-8";
}

std::string WebServer::buildStateJson() const {
    auto& sys = BaggageControlSystem::instance();
    auto stats = sys.getStats();
    const auto& bags = sys.getBags();
    const auto& logs = sys.getNotificationLog();

    std::ostringstream oss;
    oss << "{";
    oss << "\"strategy\":\"" << jsonEscape(sys.getRoutingStrategy()->getName()) << "\",";
    oss << "\"strategyDescription\":\"" << jsonEscape(sys.getRoutingStrategy()->getDescription()) << "\",";
    oss << "\"stats\":{"
        << "\"total\":" << stats.totalBags << ","
        << "\"checkedIn\":" << stats.checkedIn << ","
        << "\"inTransit\":" << stats.inTransit << ","
        << "\"held\":" << stats.heldForInspection << ","
        << "\"delivered\":" << stats.delivered
        << "},";

    oss << "\"bags\":[";
    for (size_t i = 0; i < bags.size(); ++i) {
        const auto& rec = bags[i];
        if (i > 0) oss << ",";
        oss << "{";
        oss << "\"id\":\"" << jsonEscape(rec.bag->getId()) << "\",";
        oss << "\"passenger\":\"" << jsonEscape(rec.bag->getPassengerName()) << "\",";
        oss << "\"flight\":\"" << jsonEscape(rec.bag->getFlightNumber()) << "\",";
        oss << "\"type\":\"" << jsonEscape(toString(rec.bag->getType())) << "\",";
        oss << "\"weight\":" << std::fixed << std::setprecision(1) << rec.bag->getWeightKg() << ",";
        oss << "\"strategy\":\"" << jsonEscape(rec.routeStrategyName) << "\",";
        oss << "\"estimatedMinutes\":" << rec.estimatedMinutes << ",";
        oss << "\"currentCheckpoint\":\"" << jsonEscape(toString(rec.currentCheckpoint())) << "\",";
        oss << "\"currentCheckpointId\":" << static_cast<int>(rec.currentCheckpoint()) << ",";
        oss << "\"status\":\"" << jsonEscape(toString(rec.status)) << "\",";
        oss << "\"isHeld\":" << (rec.status == BagStatus::HeldForInspection ? "true" : "false") << ",";
        oss << "\"isDelivered\":" << (rec.status == BagStatus::Delivered ? "true" : "false") << ",";
        oss << "\"handlingNotes\":\"" << jsonEscape(rec.bag->getHandlingNotes()) << "\",";

        oss << "\"tags\":[";
        auto tags = rec.bag->getTags();
        for (size_t t = 0; t < tags.size(); ++t) {
            if (t > 0) oss << ",";
            oss << "\"" << jsonEscape(toString(tags[t])) << "\"";
        }
        oss << "],";

        oss << "\"route\":[";
        for (size_t r = 0; r < rec.route.size(); ++r) {
            if (r > 0) oss << ",";
            oss << static_cast<int>(rec.route[r]);
        }
        oss << "],";

        oss << "\"history\":[";
        for (size_t h = 0; h < rec.history.size(); ++h) {
            if (h > 0) oss << ",";
            oss << "{\"timestamp\":\"" << jsonEscape(rec.history[h].timestamp)
                << "\",\"checkpoint\":\"" << jsonEscape(toString(rec.history[h].checkpoint))
                << "\",\"note\":\"" << jsonEscape(rec.history[h].note) << "\"}";
        }
        oss << "]";
        oss << "}";
    }
    oss << "],";

    oss << "\"notifications\":[";
    size_t startIdx = logs.size() > 80 ? logs.size() - 80 : 0;
    for (size_t i = startIdx; i < logs.size(); ++i) {
        if (i > startIdx) oss << ",";
        oss << "{\"timestamp\":\"" << jsonEscape(logs[i].timestamp)
            << "\",\"bagId\":\"" << jsonEscape(logs[i].bagId)
            << "\",\"passenger\":\"" << jsonEscape(logs[i].passengerName)
            << "\",\"flight\":\"" << jsonEscape(logs[i].flightNumber)
            << "\",\"checkpoint\":\"" << jsonEscape(toString(logs[i].checkpoint))
            << "\",\"message\":\"" << jsonEscape(logs[i].message) << "\"}";
    }
    oss << "]";
    oss << "}";
    return oss.str();
}

std::string WebServer::handleRequest(const std::string& method,
                                     const std::string& path,
                                     const std::string& body,
                                     std::string& outContentType,
                                     int& outStatus) {
    auto& sys = BaggageControlSystem::instance();
    outStatus = 200;

    if (path == "/api/state" && method == "GET") {
        outContentType = "application/json; charset=utf-8";
        return buildStateJson();
    }

    if (path == "/api/checkin" && method == "POST") {
        std::string passenger = extractJsonString(body, "passenger", "Alex Carter");
        if (passenger.empty()) passenger = "Alex Carter";
        std::string flight = extractJsonString(body, "flight", "SB-402");
        if (flight.empty()) flight = "SB-402";
        std::string typeStr = extractJsonString(body, "type", "Standard");
        double weight = extractJsonDouble(body, "weight", 18.5);
        if (weight <= 0.0) weight = 18.5;

        BagType type = BagType::Standard;
        if (typeStr == "Oversize") type = BagType::Oversize;
        else if (typeStr == "Fragile") type = BagType::Fragile;

        std::vector<HandlingTag> tags;
        if (extractJsonBool(body, "priority", false)) tags.push_back(HandlingTag::Priority);
        if (extractJsonBool(body, "fragile", false)) tags.push_back(HandlingTag::Fragile);
        if (extractJsonBool(body, "hold", false)) tags.push_back(HandlingTag::HoldForInspection);

        std::string newId = sys.checkInBag(type, passenger, flight, weight, tags, false);
        outContentType = "application/json; charset=utf-8";
        return "{\"bagId\":\"" + jsonEscape(newId) + "\",\"state\":" + buildStateJson() + "}";
    }

    if (path == "/api/demo" && method == "POST") {
        auto prev = sys.getRoutingStrategy();
        sys.setRoutingStrategy(std::make_shared<FastestRouteStrategy>());
        sys.checkInBag(BagType::Standard, "Alex Carter", "SB-402", 18.5, {HandlingTag::Priority}, false);
        sys.checkInBag(BagType::Fragile, "Maya Lin", "SB-118", 11.2,
                       {HandlingTag::Fragile, HandlingTag::HoldForInspection}, false);
        sys.setRoutingStrategy(std::make_shared<TransferPriorityRouteStrategy>());
        sys.checkInBag(BagType::Oversize, "Omar Hassan", "SB-775", 31.0, {}, false);
        sys.checkInBag(BagType::Standard, "Elena Novak", "SB-775", 16.0,
                       {HandlingTag::Priority, HandlingTag::Fragile}, false);
        sys.setRoutingStrategy(prev);
        outContentType = "application/json; charset=utf-8";
        return buildStateJson();
    }

    if (path == "/api/strategy" && method == "POST") {
        std::string strat = extractJsonString(body, "strategy", "fastest");
        if (strat == "transfer" || strat == "Transfer-Priority") {
            sys.setRoutingStrategy(std::make_shared<TransferPriorityRouteStrategy>());
        } else {
            sys.setRoutingStrategy(std::make_shared<FastestRouteStrategy>());
        }
        sys.reroutePendingBags();
        outContentType = "application/json; charset=utf-8";
        return buildStateJson();
    }

    if (path == "/api/step" && method == "POST") {
        std::string bagId = extractJsonString(body, "bagId", "");
        int moved = 0;
        if (!bagId.empty()) {
            moved = sys.advanceBag(bagId) ? 1 : 0;
        } else {
            moved = sys.advanceAll();
        }
        outContentType = "application/json; charset=utf-8";
        return "{\"moved\":" + std::to_string(moved) + ",\"state\":" + buildStateJson() + "}";
    }

    if (path == "/api/clear-hold" && method == "POST") {
        std::string bagId = extractJsonString(body, "bagId", "");
        bool cleared = false;
        if (!bagId.empty()) {
            cleared = sys.clearInspectionHold(bagId);
        }
        if (!cleared) {
            for (const auto& b : sys.getBags()) {
                if (b.status == BagStatus::HeldForInspection) {
                    cleared = sys.clearInspectionHold(b.bag->getId());
                    break;
                }
            }
        }
        outContentType = "application/json; charset=utf-8";
        return "{\"cleared\":" + std::string(cleared ? "true" : "false") + ",\"state\":" + buildStateJson() + "}";
    }

    if (path == "/api/report" && method == "GET") {
        outContentType = "text/plain; charset=utf-8";
        return sys.generateFinalReport();
    }

    if (path == "/api/reset" && method == "POST") {
        sys.reset();
        outContentType = "application/json; charset=utf-8";
        return buildStateJson();
    }

    // Static file serving from webRoot_
    std::string relPath = (path == "/" || path.empty()) ? "/index.html" : path;
    // Strip query string
    size_t qpos = relPath.find('?');
    if (qpos != std::string::npos) {
        relPath = relPath.substr(0, qpos);
    }
    if (relPath.find("..") != std::string::npos) {
        outStatus = 403;
        outContentType = "text/plain";
        return "Forbidden";
    }

    std::string fullPath = webRoot_ + relPath;
    std::ifstream file(fullPath, std::ios::binary);
    if (!file) {
        outStatus = 404;
        outContentType = "text/plain";
        return "Not Found: " + relPath;
    }

    std::ostringstream ss;
    ss << file.rdbuf();
    outContentType = contentTypeForPath(relPath);
    return ss.str();
}

void WebServer::handleClient(uintptr_t clientSocket) {
    SOCKET client = static_cast<SOCKET>(clientSocket);

    DWORD timeoutMs = 2000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));

    std::string raw;
    char buf[4096];
    size_t headerEnd = std::string::npos;
    size_t contentLength = 0;

    while (true) {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        raw.append(buf, n);

        if (headerEnd == std::string::npos) {
            headerEnd = raw.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                std::string headers = raw.substr(0, headerEnd);
                std::string lower = headers;
                std::transform(lower.begin(), lower.end(), lower.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                size_t clPos = lower.find("content-length:");
                if (clPos != std::string::npos) {
                    size_t lineEnd = lower.find("\r\n", clPos);
                    std::string numStr = headers.substr(clPos + 15,
                        lineEnd == std::string::npos ? std::string::npos : lineEnd - (clPos + 15));
                    try {
                        contentLength = static_cast<size_t>(std::stoul(numStr));
                    } catch (...) {
                        contentLength = 0;
                    }
                }
            }
        }

        if (headerEnd != std::string::npos && raw.size() >= headerEnd + 4 + contentLength) {
            break;
        }
    }

    if (!raw.empty() && headerEnd != std::string::npos) {
        size_t firstLineEnd = raw.find("\r\n");
        std::string reqLine = raw.substr(0, firstLineEnd);
        std::istringstream rl(reqLine);
        std::string method, path;
        rl >> method >> path;

        std::string body = raw.substr(headerEnd + 4, contentLength);
        std::string contentType = "text/plain";
        int status = 200;
        std::string respBody;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            respBody = handleRequest(method, path, body, contentType, status);
        }

        std::string statusText = (status == 200) ? "OK" : (status == 404 ? "Not Found" : "Error");
        std::ostringstream resp;
        resp << "HTTP/1.1 " << status << " " << statusText << "\r\n"
             << "Content-Type: " << contentType << "\r\n"
             << "Content-Length: " << respBody.size() << "\r\n"
             << "Cache-Control: no-cache\r\n"
             << "Connection: close\r\n\r\n"
             << respBody;

        std::string out = resp.str();
        size_t sentTotal = 0;
        while (sentTotal < out.size()) {
            int s = send(client, out.data() + sentTotal, static_cast<int>(out.size() - sentTotal), 0);
            if (s <= 0) break;
            sentTotal += static_cast<size_t>(s);
        }
    }

    closesocket(client);
}

bool WebServer::run() {
    WSADATA wsaData{};
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return false;
    }

    // Dual-stack IPv6+IPv4 socket so both ::1 and 127.0.0.1 connect immediately
    SOCKET listenSock = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
    bool dualStack = false;
    if (listenSock != INVALID_SOCKET) {
        int v6only = 0;
        int opt = 1;
        setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));
        if (setsockopt(listenSock, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char*>(&v6only), sizeof(v6only)) == 0) {
            sockaddr_in6 addr6{};
            addr6.sin6_family = AF_INET6;
            addr6.sin6_addr = in6addr_any;
            addr6.sin6_port = htons(static_cast<u_short>(port_));
            if (bind(listenSock, reinterpret_cast<sockaddr*>(&addr6), sizeof(addr6)) != SOCKET_ERROR) {
                dualStack = true;
            }
        }
        if (!dualStack) {
            closesocket(listenSock);
            listenSock = INVALID_SOCKET;
        }
    }

    if (!dualStack) {
        listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listenSock == INVALID_SOCKET) {
            WSACleanup();
            return false;
        }
        int opt = 1;
        setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(static_cast<u_short>(port_));
        if (bind(listenSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
            std::cerr << "Failed to bind port " << port_ << ".\n";
            closesocket(listenSock);
            WSACleanup();
            return false;
        }
    }

    if (listen(listenSock, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(listenSock);
        WSACleanup();
        return false;
    }

    std::cout << "SkyBag Web Server running at http://localhost:" << port_ << "\n";
    std::cout << "Serving web UI from: " << webRoot_ << "\n";
    std::cout.flush();

    while (true) {
        SOCKET client = accept(listenSock, nullptr, nullptr);
        if (client == INVALID_SOCKET) {
            continue;
        }
        std::thread(&WebServer::handleClient, this, static_cast<uintptr_t>(client)).detach();
    }

    closesocket(listenSock);
    WSACleanup();
    return true;
}

} 
