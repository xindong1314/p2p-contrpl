#pragma once
#include <string>
#include <functional>

class ConnectPanel {
public:
    // Callback: (serverHost, serverPort, deviceId)
    std::function<void(const std::string&, int, const std::string&)> onConnect;
    std::function<void()> onDisconnect;

    void draw(bool connected);

private:
    char host_[128] = "127.0.0.1";
    int  port_ = 9999;
    char deviceId_[64] = "";
};
