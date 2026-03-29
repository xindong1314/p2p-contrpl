#include "ControllerSession.h"
#include <sstream>
#include <stdexcept>

ControllerSession::ControllerSession() {}
ControllerSession::~ControllerSession() { stop(); }

void ControllerSession::connect(const std::string& ip, int port) {
    sock_.connect(ip, (uint16_t)port);
    sock_.setRecvBuf(65536);

    P2PStream stream(sock_);
    if (!stream.recvResolution(remoteW_, remoteH_))
        throw std::runtime_error("Failed to receive resolution handshake");

    running_ = true;
    recvThread_ = std::thread(&ControllerSession::recvLoop, this);
    sendThread_ = std::thread(&ControllerSession::sendLoop, this);
}

void ControllerSession::stop() {
    running_ = false;
    qCv_.notify_all();
    sock_.close();
    if (sendThread_.joinable()) sendThread_.join();
    if (recvThread_.joinable()) recvThread_.join();
}

void ControllerSession::sendCommand(const std::string& cmd) {
    bool isMM = (cmd.size() >= 2 && cmd[0] == 'M' && cmd[1] == 'M');
    {
        std::lock_guard<std::mutex> lk(qMutex_);
        if (isMM) {
            if (hasPendingMM_) {
                // Replace the existing MM entry with the latest coords
                for (auto& entry : sendQ_) {
                    if (entry.size() >= 2 && entry[0] == 'M' && entry[1] == 'M') {
                        entry = cmd;
                        break;
                    }
                }
                return; // don't push a second MM
            }
            hasPendingMM_ = true;
        }
        sendQ_.push_back(cmd);
    }
    qCv_.notify_one();
}

void ControllerSession::mouseMove(int x, int y) {
    if (x == lastMX_ && y == lastMY_) return;
    lastMX_ = x;
    lastMY_ = y;
    sendCommand("MM " + std::to_string(x) + " " + std::to_string(y));
}

void ControllerSession::mousePressed(int mask) {
    sendCommand("MP " + std::to_string(mask));
}

void ControllerSession::mouseReleased(int mask) {
    sendCommand("MR " + std::to_string(mask));
}

void ControllerSession::mouseWheel(int delta) {
    sendCommand("MW " + std::to_string(delta));
}

void ControllerSession::keyPressed(int javaVk) {
    sendCommand("KP " + std::to_string(javaVk));
}

void ControllerSession::keyReleased(int javaVk) {
    sendCommand("KR " + std::to_string(javaVk));
}

void ControllerSession::sendLoop() {
    while (running_) {
        std::string cmd;
        {
            std::unique_lock<std::mutex> lk(qMutex_);
            qCv_.wait(lk, [this] { return !sendQ_.empty() || !running_; });
            if (!running_ && sendQ_.empty()) break;
            cmd = std::move(sendQ_.front());
            sendQ_.pop_front();
            if (cmd.size() >= 2 && cmd[0] == 'M' && cmd[1] == 'M')
                hasPendingMM_ = false;
        }
        try {
            sock_.sendLine(cmd);
        } catch (...) {
            break;
        }
    }
    running_ = false;
}

void ControllerSession::recvLoop() {
    P2PStream stream(sock_);
    std::vector<uint8_t> jpegBuf;
    while (running_) {
        if (!stream.recvFrame(jpegBuf)) break;
        if (onFrame) {
            int w, h;
            std::vector<uint8_t> bgra;
            if (decoder_.decode(jpegBuf.data(), jpegBuf.size(), w, h, bgra))
                onFrame(bgra, w, h);
        }
    }
    running_ = false;
    qCv_.notify_all();
    if (onDisconnected) onDisconnected();
}
