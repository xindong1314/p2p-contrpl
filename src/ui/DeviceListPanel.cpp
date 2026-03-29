#include "DeviceListPanel.h"
#include <imgui.h>

void DeviceListPanel::setDevices(const std::vector<DeviceInfo>& devices) {
    devices_ = devices;
}

void DeviceListPanel::draw() {
    ImGui::Text("Online Devices");
    ImGui::SameLine();
    if (ImGui::SmallButton("Refresh")) {
        if (onRefresh) onRefresh();
    }
    ImGui::Separator();

    if (ImGui::BeginTable("devices", 3,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY, ImVec2(0, 150))) {
        ImGui::TableSetupColumn("ID");
        ImGui::TableSetupColumn("IP");
        ImGui::TableSetupColumn("Action");
        ImGui::TableHeadersRow();

        for (const auto& d : devices_) {
            ImGui::PushID(d.id.c_str());
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(d.id.c_str());
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(d.ip.c_str());
            ImGui::TableSetColumnIndex(2);
            if (ImGui::SmallButton("Control")) {
                if (onControlRequest) onControlRequest(d.id);
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}
