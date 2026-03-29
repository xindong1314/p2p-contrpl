#include "App.h"
#include <imgui.h>
#include <string>

App::App() {}
App::~App() { shutdown(); }

void App::init(ID3D11Device* device, ID3D11DeviceContext* context) {
    d3dDevice_  = device;
    d3dContext_ = context;

    // Wire up ConnectPanel callbacks
    mainWindow.connectPanel.onConnect = [this](const std::string& host, int port,
                                               const std::string& id) {
        connectToServer(host, port, id);
    };
    mainWindow.connectPanel.onDisconnect = [this]() {
        disconnectFromServer();
    };

    // Wire up DeviceListPanel callbacks
    mainWindow.deviceListPanel.onControlRequest = [this](const std::string& id) {
        requestControl(id);
    };
    mainWindow.deviceListPanel.onRefresh = [this]() {
        signal_.sendList();
    };
}

void App::onFrame() {
    // Upload any pending screen frame to GPU texture
    if (d3dDevice_ && d3dContext_)
        mainWindow.tick(d3dDevice_, d3dContext_);

    // Draw main control panel
    mainWindow.draw(state);

    // Draw remote screen window if in controller session
    if (state.inControlSession && screenWindowOpen_)
        mainWindow.drawScreenWindow(&screenWindowOpen_);
}

void App::shutdown() {
    stopControlSession();
    disconnectFromServer();
}
void App::connectToServer(const std::string& host, int port, const std::string& id) {
    try {
        state.deviceId = id;
        state.statusMsg = "Connecting...";

        signal_.callbacks.onRegistered = [this](const std::string& myId) {
            std::lock_guard<std::mutex> lk(stateMutex_);
            state.deviceId = myId;
            state.signalConnected = true;
            state.statusMsg = "Registered as: " + myId;
            log("Registered as: " + myId);
            signal_.sendList();
        };
        signal_.callbacks.onDeviceList = [this](const std::vector<DeviceInfo>& list) {
            mainWindow.deviceListPanel.setDevices(list);
        };
        signal_.callbacks.onControlRequest = [this](const std::string& fromId,
                                                     const std::string& fromIp) {
            log("Control request from: " + fromId);
            startControlledSession(fromId);
        };
        signal_.callbacks.onConnectTo = [this](const std::string& ip, int p) {
            log("Connecting to controlled peer: " + ip + ":" + std::to_string(p));
            try {
                controller_ = std::make_unique<ControllerSession>();
                controller_->onFrame = [this](const std::vector<uint8_t>& bgra, int w, int h) {
                    mainWindow.updateScreenTexture(d3dDevice_, bgra, w, h);
                };
                controller_->onDisconnected = [this]() {
                    log("Controller session ended");
                    std::lock_guard<std::mutex> lk(stateMutex_);
                    state.inControlSession = false;
                    screenWindowOpen_ = false;
                };
                controller_->connect(ip, p);

                // Wire input callbacks
                mainWindow.onRemoteMouseMove     = [this](int x, int y) { controller_->mouseMove(x, y); };
                mainWindow.onRemoteMousePressed  = [this](int m)        { controller_->mousePressed(m); };
                mainWindow.onRemoteMouseReleased = [this](int m)        { controller_->mouseReleased(m); };
                mainWindow.onRemoteMouseWheel    = [this](int d)        { controller_->mouseWheel(d); };
                mainWindow.onRemoteKeyPressed    = [this](int k)        { controller_->keyPressed(k); };
                mainWindow.onRemoteKeyReleased   = [this](int k)        { controller_->keyReleased(k); };

                std::lock_guard<std::mutex> lk(stateMutex_);
                state.inControlSession = true;
                screenWindowOpen_ = true;
                log("Controller session started");
            } catch (const std::exception& e) {
                log(std::string("Failed to connect to peer: ") + e.what());
            }
        };
        signal_.callbacks.onError = [this](const std::string& msg) {
            log("Server error: " + msg);
        };
        signal_.callbacks.onLog = [this](const std::string& raw) {
            log(raw);
        };

        signal_.connectAndRegister(host, (uint16_t)port, id);
        log("Connecting to " + host + ":" + std::to_string(port));
    } catch (const std::exception& e) {
        state.statusMsg = std::string("Connection failed: ") + e.what();
        log(state.statusMsg);
    }
}

void App::disconnectFromServer() {
    stopControlSession();
    signal_.disconnect();
    std::lock_guard<std::mutex> lk(stateMutex_);
    state.signalConnected = false;
    state.statusMsg = "Disconnected";
}

void App::requestControl(const std::string& targetId) {
    log("Requesting control of: " + targetId);
    signal_.sendControl(targetId);
}

void App::startControlledSession(const std::string& fromId) {
    try {
        controlled_ = std::make_unique<ControlledSession>();
        int listenPort = controlled_->startListenServer();
        log("Listening for controller on port " + std::to_string(listenPort));

        controlled_->onStopped = [this]() {
            log("Controlled session ended");
            std::lock_guard<std::mutex> lk(stateMutex_);
            state.beingControlled = false;
        };

        // Notify server we're ready
        signal_.sendControlReady(fromId, listenPort);
        state.beingControlled = true;

        // Start waiting for controller in background thread
        std::thread([this]() {
            try {
                controlled_->waitForControllerAndRun();
            } catch (const std::exception& e) {
                log(std::string("Controlled session error: ") + e.what());
            }
        }).detach();

    } catch (const std::exception& e) {
        log(std::string("Failed to start controlled session: ") + e.what());
    }
}

void App::stopControlSession() {
    if (controller_) { controller_->stop(); controller_.reset(); }
    if (controlled_) { controlled_->stop(); controlled_.reset(); }
    state.inControlSession = false;
    state.beingControlled  = false;
    screenWindowOpen_      = false;
    mainWindow.onRemoteMouseMove     = nullptr;
    mainWindow.onRemoteMousePressed  = nullptr;
    mainWindow.onRemoteMouseReleased = nullptr;
    mainWindow.onRemoteMouseWheel    = nullptr;
    mainWindow.onRemoteKeyPressed    = nullptr;
    mainWindow.onRemoteKeyReleased   = nullptr;
}

void App::log(const std::string& msg) {
    mainWindow.logPanel.addLog(msg);
}

