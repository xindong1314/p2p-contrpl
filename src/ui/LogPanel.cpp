#include "LogPanel.h"
#include <imgui.h>
#include <ctime>
#include <iomanip>
#include <sstream>

void LogPanel::addLog(const std::string& msg) {
    // Format timestamp
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    localtime_s(&tm, &t);
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(2) << tm.tm_hour << ":"
        << std::setw(2) << tm.tm_min  << ":"
        << std::setw(2) << tm.tm_sec;

    std::lock_guard<std::mutex> lk(mtx_);
    entries_.push_back({oss.str(), msg});
    if (entries_.size() > 500) entries_.erase(entries_.begin());
    scrollToBottom_ = true;
}

void LogPanel::clear() {
    std::lock_guard<std::mutex> lk(mtx_);
    entries_.clear();
}

void LogPanel::draw() {
    ImGui::Text("Log");
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear")) clear();
    ImGui::Separator();
    ImGui::BeginChild("logscroll", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
    {
        std::lock_guard<std::mutex> lk(mtx_);
        for (const auto& e : entries_) {
            ImGui::TextUnformatted((e.timestamp + " " + e.msg).c_str());
        }
    }
    if (scrollToBottom_) {
        ImGui::SetScrollHereY(1.0f);
        scrollToBottom_ = false;
    }
    ImGui::EndChild();
}
