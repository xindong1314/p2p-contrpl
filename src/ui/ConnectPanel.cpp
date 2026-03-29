#include "ConnectPanel.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <imgui.h>
#include <string>

void ConnectPanel::draw(bool connected) {
    if (!connected) {
        ImGui::InputText("Server Host", host_, sizeof(host_));
        ImGui::InputInt("Port", &port_);
        ImGui::InputText("Device ID", deviceId_, sizeof(deviceId_));
        if (ImGui::Button("Connect")) {
            if (onConnect) {
                std::string id = deviceId_;
                if (id.empty()) id = "cpp-" + std::to_string(GetTickCount64());
                onConnect(host_, port_, id);
            }
        }
    } else {
        ImGui::TextColored(ImVec4(0,1,0,1), "Connected to server");
        if (ImGui::Button("Disconnect")) {
            if (onDisconnect) onDisconnect();
        }
    }
}
