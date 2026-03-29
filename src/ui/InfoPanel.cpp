#include "InfoPanel.h"
#include "App.h"
#include <imgui.h>

void InfoPanel::draw(const AppState& state) {
    ImGui::Text("Device ID: %s", state.deviceId.c_str());
    ImGui::Text("Status:    %s", state.statusMsg.c_str());
}
