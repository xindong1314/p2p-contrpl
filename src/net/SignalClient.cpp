#include "SignalClient.h"
#include <stdexcept>
#include <chrono>
#include <iostream>

using json = nlohmann::json;

SignalClient::SignalClient() {}

SignalClient::~SignalClient() {
    disconnect();
}

void SignalClient::connectAndRegister(const std::string& host, uint16_t port,
                                       const std::string& deviceId) {
    myId_ = deviceId;
    sock_.connect(host, port);
    connected_ = true;
    running_ = true;

    // Send register message
    send({{"type", "register"}, {"deviceId", deviceId}});

    recvThread_ = std::thread(&SignalClient::recvLoop, this);
    heartbeatThread_ = std::thread(&SignalClient::heartbeatLoop, this);
}

void SignalClient::sendControl(const std::string& targetId) {
    send({{"type", "control"}, {"targetId", targetId}});
}

void SignalClient::sendControlReady(const std::string& controllerId, int listenPort) {
    send({{"type", "controlReady"}, {"toId", controllerId}, {"remotePort", listenPort}});
}

void SignalClient::sendList() {
    send({{"type", "list"}});
}

void SignalClient::disconnect() {
    running_ = false;
    connected_ = false;
    sock_.close();
    if (recvThread_.joinable()) recvThread_.join();
    if (heartbeatThread_.joinable()) heartbeatThread_.join();
}

void SignalClient::send(const json& j) {
    std::lock_guard<std::mutex> lk(sendMutex_);
    if (!sock_.isValid()) return;
    std::string line = j.dump();
    if (callbacks.onLog) callbacks.onLog(">> " + line);
    sock_.sendLine(line);
}

void SignalClient::recvLoop() {
    std::string line;
    while (running_ && sock_.isValid()) {
        if (!sock_.readLine(line)) break;
        if (callbacks.onLog) callbacks.onLog("<< " + line);
        try {
            auto j = json::parse(line);
            handleMessage(j);
        } catch (...) {}
    }
    connected_ = false;
}
void SignalClient::heartbeatLoop() {
    while (running_) {
        for (int i = 0; i < 150 && running_; i++)
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (running_ && sock_.isValid()) {
            send({{"type", "ping"}});
        }
    }
}

void SignalClient::handleMessage(const json& j) {
    std::string type = j.value("type", "");

    if (type == "registered") {
        std::string id = j.value("deviceId", myId_);
        myId_ = id;
        if (callbacks.onRegistered) callbacks.onRegistered(id);

    } else if (type == "deviceList") {
        std::vector<DeviceInfo> list;
        if (j.contains("devices") && j["devices"].is_array()) {
            for (auto& d : j["devices"]) {
                DeviceInfo info;
                info.id = d.value("deviceId", "");
                info.ip = d.value("ip", "");
                list.push_back(info);
            }
        }
        if (callbacks.onDeviceList) callbacks.onDeviceList(list);

    } else if (type == "controlRequest") {
        // Server tells us: someone wants to control us
        std::string fromId = j.value("fromId", "");
        std::string fromIp = j.value("fromIp", "");
        if (callbacks.onControlRequest) callbacks.onControlRequest(fromId, fromIp);

    } else if (type == "connectTo") {
        // Server tells controller: connect to this IP:port
        std::string ip = j.value("ip", "");
        int port = j.value("port", 0);
        if (callbacks.onConnectTo) callbacks.onConnectTo(ip, port);

    } else if (type == "pong") {
        // heartbeat ack, ignore

    } else if (type == "error") {
        std::string msg = j.contains("msg") ? j.value("msg", "") : j.value("message", "unknown error");
        if (callbacks.onError) callbacks.onError(msg);
    }
}

