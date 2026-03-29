#pragma once
#include <string>
#include <vector>
#include <mutex>
#include <chrono>

class LogPanel {
public:
    void addLog(const std::string& msg);
    void draw();  // ImGui draw call
    void clear();

private:
    struct Entry {
        std::string timestamp;
        std::string msg;
    };
    std::vector<Entry> entries_;
    std::mutex mtx_;
    bool scrollToBottom_ = true;
};
