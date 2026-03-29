#pragma once
#include <string>
#include <memory>
#include <atomic>
#include <mutex>

#include "net/SignalClient.h"
#include "controlled/ControlledSession.h"
#include "controller/ControllerSession.h"
#include "ui/MainWindow.h"

// Shared state read by UI panels
struct AppState {
    std::string deviceId;
    std::string statusMsg   = "Not connected";
    bool signalConnected    = false;
    bool inControlSession   = false;  // we are controlling someone
    bool beingControlled    = false;  // we are being controlled
};

class App {
public:
    App();
    ~App();

    // Call once after D3D11 device is created
    void init(ID3D11Device* device, ID3D11DeviceContext* context);

    // Call once per frame from the message loop
    void onFrame();

    // Call when window receives WM_DESTROY
    void shutdown();

    MainWindow mainWindow;
    AppState   state;

private:
    void connectToServer(const std::string& host, int port, const std::string& id);
    void disconnectFromServer();
    void requestControl(const std::string& targetId);
    void startControlledSession(const std::string& fromId);
    void stopControlSession();

    void log(const std::string& msg);

    SignalClient signal_;
    std::unique_ptr<ControlledSession>  controlled_;
    std::unique_ptr<ControllerSession>  controller_;

    ID3D11Device*        d3dDevice_  = nullptr;
    ID3D11DeviceContext* d3dContext_ = nullptr;

    bool screenWindowOpen_ = false;
    std::mutex stateMutex_;
};
