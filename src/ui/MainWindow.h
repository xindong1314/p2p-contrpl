#pragma once
#include "InfoPanel.h"
#include "ConnectPanel.h"
#include "DeviceListPanel.h"
#include "LogPanel.h"

#include <imgui.h>
#include <d3d11.h>
#include <vector>
#include <mutex>
#include <atomic>
#include <functional>

struct AppState;

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    InfoPanel       infoPanel;
    ConnectPanel    connectPanel;
    DeviceListPanel deviceListPanel;
    LogPanel        logPanel;

    // Call once per frame
    void draw(AppState& state);

    // Update screen texture from BGRA data (called from recv thread)
    void updateScreenTexture(ID3D11Device* device,
                             const std::vector<uint8_t>& bgra,
                             int w, int h);

    // Upload pending frame to GPU + draw screen window (call from main thread)
    void tick(ID3D11Device* device, ID3D11DeviceContext* ctx);
    void drawScreenWindow(bool* open);

    // Input event callbacks (set by App when controller session is active)
    std::function<void(int,int)> onRemoteMouseMove;
    std::function<void(int)>     onRemoteMousePressed;
    std::function<void(int)>     onRemoteMouseReleased;
    std::function<void(int)>     onRemoteMouseWheel;
    std::function<void(int)>     onRemoteKeyPressed;
    std::function<void(int)>     onRemoteKeyReleased;

private:
    ID3D11ShaderResourceView* screenSrv_ = nullptr;
    ID3D11Texture2D*          screenTex_ = nullptr;
    std::vector<uint8_t>      pendingBgra_;
    int pendingW_ = 0, pendingH_ = 0;
    int texW_ = 0,     texH_ = 0;
    std::mutex frameMutex_;
    std::atomic<bool> frameDirty_{false};

    void uploadPendingFrame(ID3D11Device* device, ID3D11DeviceContext* ctx);
    // Track mouse button state for the remote screen window
    bool mouseButtons_[3] = {false, false, false}; // left, middle, right
    bool mouseInScreen_ = false; // true when mouse is hovering over remote screen
    bool prevKeyStates_[256] = {};  // previous GetAsyncKeyState for each Win32 VK

    static int win32VkToJavaVk(int vk);

    // Map ImGui key to Java VK code (returns -1 if not mapped)
    static int imguiKeyToJavaVk(ImGuiKey key);
};
