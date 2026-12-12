#pragma once

#include <mutex>
#include <string>

namespace skybag {

class WebServer {
public:
    WebServer(int port, std::string webRoot);
    bool run();

private:
    void handleClient(uintptr_t clientSocket);
    std::string handleRequest(const std::string& method,
                              const std::string& path,
                              const std::string& body,
                              std::string& outContentType,
                              int& outStatus);

    std::string buildStateJson() const;
    static std::string jsonEscape(const std::string& s);
    static std::string extractJsonString(const std::string& json, const std::string& key, const std::string& def = "");
    static double extractJsonDouble(const std::string& json, const std::string& key, double def = 18.0);
    static bool extractJsonBool(const std::string& json, const std::string& key, bool def = false);
    static std::string contentTypeForPath(const std::string& path);

    int port_;
    std::string webRoot_;
    std::mutex mutex_;
};

} 
