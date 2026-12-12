#include "WebServer.h"

#include <windows.h>
#include <shellapi.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;

static std::string findWebRoot() {
    // Check relative to current working directory and executable directory
    char exePath[MAX_PATH]{};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    fs::path exeDir = fs::path(exePath).parent_path();

    const fs::path candidates[] = {
        fs::current_path() / "web",
        exeDir / "web",
        exeDir.parent_path() / "web",
        exeDir.parent_path().parent_path() / "web"
    };

    for (const auto& p : candidates) {
        if (fs::exists(p / "index.html")) {
            return p.string();
        }
    }
    return (fs::current_path() / "web").string();
}

int main(int argc, char* argv[]) {
    int port = 8080;
    bool autoOpen = true;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-open") {
            autoOpen = false;
        } else if (arg == "--port" && i + 1 < argc) {
            port = std::stoi(argv[++i]);
        }
    }

    std::string webRoot = findWebRoot();
    if (autoOpen) {
        std::string url = "http://localhost:" + std::to_string(port);
        std::thread([url]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }).detach();
    }

    skybag::WebServer server(port, webRoot);
    return server.run() ? 0 : 1;
}
