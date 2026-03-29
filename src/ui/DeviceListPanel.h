#pragma once
#include <vector>
#include <string>
#include <functional>
#include "net/SignalClient.h"

class DeviceListPanel {
public:
    // Callback: deviceId to control
    std::function<void(const std::string&)> onControlRequest;
    std::function<void()> onRefresh;

    void setDevices(const std::vector<DeviceInfo>& devices);
    void draw();

private:
    std::vector<DeviceInfo> devices_;
};
