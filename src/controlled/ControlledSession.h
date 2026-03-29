#pragma once
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <functional>
#include <string>

#include "net/TcpSocket.h"
#include "capture/DxgiCapture.h"
#include "capture/DirtyCheck.h"
#include "codec/JpegEncoder.h"
#include "input/InputInjector.h"

// Three-thread capture pipeline:
//   CaptureThread  -> captureQ (cap=2, drop-oldest)
//   CompressThread -> sendQ    (cap=2, blocking)
//   SendThread     -> socket
// Plus a CommandRecvThread for incoming mouse/keyboard commands.
class ControlledSession {
public:
    ControlledSession();
    ~ControlledSession();

    // Start TCP listen server on a free port; returns the chosen port.
    int startListenServer();

    // Block until controller connects, then start all pipeline threads.
    void waitForControllerAndRun();

    // Stop all threads and close sockets.
    void stop();

    bool isRunning() const { return running_; }

    // Called when session ends (e.g. connection dropped)
    std::function<void()> onStopped;

private:
    void captureThread();
    void compressThread();
    void sendThread();
    void commandRecvThread();
    void handleCommand(const std::string& cmd);

    // Bounded queue helpers
    template<typename T>
    struct BoundedQueue {
        std::queue<T> q;
        std::mutex mtx;
        std::condition_variable cv;
        int cap;
        explicit BoundedQueue(int c) : cap(c) {}

        // Push; if full, drop oldest
        void pushDrop(T item) {
            std::unique_lock<std::mutex> lk(mtx);
            if ((int)q.size() >= cap) q.pop();
            q.push(std::move(item));
            cv.notify_one();
        }

        // Push blocking (wait if full)
        void pushBlock(T item, std::atomic<bool>& running) {
            std::unique_lock<std::mutex> lk(mtx);
            cv.wait(lk, [&]{ return (int)q.size() < cap || !running; });
            if (!running) return;
            q.push(std::move(item));
            cv.notify_one();
        }

        bool pop(T& item, std::atomic<bool>& running) {
            std::unique_lock<std::mutex> lk(mtx);
            cv.wait(lk, [&]{ return !q.empty() || !running; });
            if (q.empty()) return false;
            item = std::move(q.front());
            q.pop();
            cv.notify_all();
            return true;
        }

        void notifyAll() {
            std::lock_guard<std::mutex> lk(mtx);
            cv.notify_all();
        }

        // Returns true if queue is at capacity (caller must not hold mtx)
        bool isFull() {
            std::lock_guard<std::mutex> lk(mtx);
            return (int)q.size() >= cap;
        }
    };

    TcpSocket listenSock_;
    TcpSocket clientSock_;

    DxgiCapture capture_;
    JpegEncoder encoder_;
    InputInjector injector_;

    BoundedQueue<std::vector<uint8_t>> captureQ_{1};
    BoundedQueue<std::vector<uint8_t>> sendQ_{1};

    std::vector<uint8_t> prevFrame_;

    std::atomic<bool> running_{false};
    std::thread capThread_, compThread_, sndThread_, cmdThread_;

    int jpegQuality_ = 60;  // current quality, adapted each frame
    static constexpr int kQualityMin = 30;
    static constexpr int kQualityMax = 75;
    static constexpr int kQualityStep = 5;
};
