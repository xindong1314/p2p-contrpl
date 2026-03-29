#pragma once
#include <thread>
#include <atomic>
#include <functional>
#include <vector>
#include <string>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <chrono>

#include "net/TcpSocket.h"
#include "net/P2PStream.h"
#include "codec/JpegDecoder.h"

// Manages the controller side of a P2P session:
//   - Connects to the controlled peer's TCP server
//   - Receives JPEG frames and decodes them
//   - Sends mouse/keyboard commands via async send thread (never blocks caller)
class ControllerSession {
public:
    ControllerSession();
    ~ControllerSession();

    void connect(const std::string& ip, int port);

    // Enqueue a command (non-blocking). MM commands replace any pending MM.
    void sendCommand(const std::string& cmd);

    void mouseMove(int x, int y);
    void mousePressed(int mask);
    void mouseReleased(int mask);
    void mouseWheel(int delta);
    void keyPressed(int javaVk);
    void keyReleased(int javaVk);

    void stop();
    bool isRunning() const { return running_; }

    int remoteWidth()  const { return remoteW_; }
    int remoteHeight() const { return remoteH_; }

    std::function<void(const std::vector<uint8_t>& bgra, int w, int h)> onFrame;
    std::function<void()> onDisconnected;

private:
    void recvLoop();
    void sendLoop();   // dedicated send thread

    TcpSocket sock_;
    JpegDecoder decoder_;
    std::atomic<bool> running_{false};
    std::thread recvThread_;
    std::thread sendThread_;

    // Send queue
    std::deque<std::string> sendQ_;
    std::mutex              qMutex_;
    std::condition_variable qCv_;
    bool hasPendingMM_ = false;  // true when sendQ_ already contains an MM entry

    int remoteW_ = 0;
    int remoteH_ = 0;

    // Mouse move dedup
    int lastMX_ = -1, lastMY_ = -1;
};
