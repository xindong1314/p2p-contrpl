#include "ControlledSession.h"
#include "net/P2PStream.h"
#include <sstream>
#include <stdexcept>
#include <chrono>

ControlledSession::ControlledSession() {}

ControlledSession::~ControlledSession() { stop(); }

int ControlledSession::startListenServer() {
    // Bind on port 0 to get a free port
    listenSock_.listen(0);

    // Query the actual port assigned
    sockaddr_in addr{};
    int len = sizeof(addr);
    getsockname(listenSock_.raw(), (sockaddr*)&addr, &len);
    return ntohs(addr.sin_port);
}

void ControlledSession::waitForControllerAndRun() {
    clientSock_ = listenSock_.accept();
    clientSock_.setRecvBuf(65536);
    listenSock_.close();

    // Send resolution handshake
    capture_.init();
    P2PStream stream(clientSock_);
    stream.sendResolution(capture_.width(), capture_.height());
    injector_.setScreenSize(capture_.width(), capture_.height());

    running_ = true;
    capThread_  = std::thread(&ControlledSession::captureThread,    this);
    compThread_ = std::thread(&ControlledSession::compressThread,   this);
    sndThread_  = std::thread(&ControlledSession::sendThread,       this);
    cmdThread_  = std::thread(&ControlledSession::commandRecvThread,this);
}

void ControlledSession::stop() {
    running_ = false;
    captureQ_.notifyAll();
    sendQ_.notifyAll();
    clientSock_.close();
    listenSock_.close();
    if (capThread_.joinable())  capThread_.join();
    if (compThread_.joinable()) compThread_.join();
    if (sndThread_.joinable())  sndThread_.join();
    if (cmdThread_.joinable())  cmdThread_.join();
    capture_.release();
}
void ControlledSession::captureThread() {
    while (running_) {
        try {
            CapturedFrame frame;
            bool got = capture_.captureFrame(frame, 5);
            if (!got) continue;

            // Dirty check
            if (!prevFrame_.empty() &&
                !isDirty(prevFrame_.data(), frame.bgra.data(),
                         frame.width, frame.height)) {
                continue;
            }
            captureQ_.pushDrop(frame.bgra);   // copy into queue
            prevFrame_ = std::move(frame.bgra);     // move for next dirty check
        } catch (const std::exception& e) {
            std::string msg = e.what();
            if (msg == "DXGI_ERROR_ACCESS_LOST") {
                try { capture_.init(); } catch (...) {}
            } else {
                break;
            }
        }
    }
    running_ = false;
    captureQ_.notifyAll();
}

void ControlledSession::compressThread() {
    while (running_) {
        std::vector<uint8_t> bgra;
        if (!captureQ_.pop(bgra, running_)) break;

        // Adapt quality: backpressure from sendQ means network is slow
        if (sendQ_.isFull()) {
            jpegQuality_ -= kQualityStep;
            if (jpegQuality_ < kQualityMin) jpegQuality_ = kQualityMin;
        } else {
            jpegQuality_ += 1;
            if (jpegQuality_ > kQualityMax) jpegQuality_ = kQualityMax;
        }

        int w = capture_.width();
        int h = capture_.height();
        std::vector<uint8_t> jpeg;
        if (encoder_.encode(bgra.data(), w, h, jpegQuality_, jpeg)) {
            sendQ_.pushDrop(std::move(jpeg));
        }
    }
    running_ = false;
    sendQ_.notifyAll();
}

void ControlledSession::sendThread() {
    P2PStream stream(clientSock_);
    while (running_) {
        std::vector<uint8_t> jpeg;
        if (!sendQ_.pop(jpeg, running_)) break;
        try {
            stream.sendFrame(jpeg.data(), jpeg.size());
        } catch (...) {
            break;
        }
    }
    running_ = false;
    captureQ_.notifyAll();
    if (onStopped) onStopped();
}

void ControlledSession::commandRecvThread() {
    std::string line;
    while (running_) {
        if (!clientSock_.readLine(line)) break;
        handleCommand(line);
    }
    running_ = false;
    captureQ_.notifyAll();
    sendQ_.notifyAll();
}

void ControlledSession::handleCommand(const std::string& cmd) {
    if (cmd.size() < 2) return;
    std::istringstream ss(cmd);
    std::string type;
    ss >> type;

    if (type == "MM") {
        int x, y;
        ss >> x >> y;
        injector_.mouseMove(x, y);
    } else if (type == "MP") {
        int mask;
        ss >> mask;
        injector_.mousePressed(mask);
    } else if (type == "MR") {
        int mask;
        ss >> mask;
        injector_.mouseReleased(mask);
    } else if (type == "MW") {
        int delta;
        ss >> delta;
        injector_.mouseWheel(delta);
    } else if (type == "KP") {
        int vk;
        ss >> vk;
        injector_.keyPressed(vk);
    } else if (type == "KR") {
        int vk;
        ss >> vk;
        injector_.keyReleased(vk);
    }
}

