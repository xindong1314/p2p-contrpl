#pragma once
#include "TcpSocket.h"
#include <string>
#include <vector>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>
#include <nlohmann/json.hpp>

struct DeviceInfo {
    std::string id;
    std::string ip;
};

// Callbacks fired on the receive thread
struct SignalCallbacks {
    std::function<void(const std::string& myId)>              onRegistered;
    std::function<void(const std::vector<DeviceInfo>& list)>  onDeviceList;
    // Server asks us to act as controlled (we are the target)
    std::function<void(const std::string& fromId,
                       const std::string& fromIp)>            onControlRequest;
    // Server tells us to connect to a controlled peer
    std::function<void(const std::string& targetIp,
                       int port)>                             onConnectTo;
    std::function<void(const std::string& msg)>               onError;
    std::function<void(const std::string& raw)>               onLog;
};

class SignalClient {
public:
    SignalClient();
    ~SignalClient();

    // Connect and register with the signaling server
    void connectAndRegister(const std::string& host, uint16_t port,
                             const std::string& deviceId);

    // Request to control another device
    void sendControl(const std::string& targetId);

    // Notify server that we are ready as controlled (TCP server up on port)
    void sendControlReady(const std::string& controllerId, int listenPort);

    // Request updated device list
    void sendList();

    void disconnect();
    bool isConnected() const { return connected_; }
    const std::string& myId() const { return myId_; }

    SignalCallbacks callbacks;

private:
    void recvLoop();
    void heartbeatLoop();
    void handleMessage(const nlohmann::json& j);
    void send(const nlohmann::json& j);

    TcpSocket sock_;
    std::string myId_;
    std::atomic<bool> connected_{false};
    std::atomic<bool> running_{false};
    std::thread recvThread_;
    std::thread heartbeatThread_;
    std::mutex sendMutex_;
};
