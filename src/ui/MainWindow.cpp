#include "MainWindow.h"
#include "App.h"
#include <imgui.h>
#include <cstring>

MainWindow::MainWindow() {}

MainWindow::~MainWindow() {
    if (screenSrv_) { screenSrv_->Release(); screenSrv_ = nullptr; }
    if (screenTex_) { screenTex_->Release(); screenTex_ = nullptr; }
}

void MainWindow::draw(AppState& state) {
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(480, 600), ImGuiCond_Always);
    ImGui::Begin("P2P Remote Control", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse);

    if (ImGui::CollapsingHeader("Info", ImGuiTreeNodeFlags_DefaultOpen))
        infoPanel.draw(state);

    if (ImGui::CollapsingHeader("Connection", ImGuiTreeNodeFlags_DefaultOpen))
        connectPanel.draw(state.signalConnected);

    if (state.signalConnected) {
        if (ImGui::CollapsingHeader("Devices", ImGuiTreeNodeFlags_DefaultOpen))
            deviceListPanel.draw();
    }

    if (ImGui::CollapsingHeader("Log", ImGuiTreeNodeFlags_DefaultOpen))
        logPanel.draw();

    ImGui::End();
}

void MainWindow::updateScreenTexture(ID3D11Device* /*device*/,
                                      const std::vector<uint8_t>& bgra,
                                      int w, int h) {
    std::lock_guard<std::mutex> lk(frameMutex_);
    pendingBgra_ = bgra;
    pendingW_ = w;
    pendingH_ = h;
    frameDirty_ = true;
}

void MainWindow::uploadPendingFrame(ID3D11Device* device, ID3D11DeviceContext* ctx) {
    if (!frameDirty_) return;
    std::vector<uint8_t> bgra;
    int w, h;
    {
        std::lock_guard<std::mutex> lk(frameMutex_);
        bgra = pendingBgra_;
        w = pendingW_;
        h = pendingH_;
        frameDirty_ = false;
    }
    if (bgra.empty()) return;

    // Recreate texture if size changed
    if (w != texW_ || h != texH_) {
        if (screenSrv_) { screenSrv_->Release(); screenSrv_ = nullptr; }
        if (screenTex_) { screenTex_->Release(); screenTex_ = nullptr; }

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = w; desc.Height = h;
        desc.MipLevels = 1; desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        device->CreateTexture2D(&desc, nullptr, &screenTex_);

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
        srvDesc.Format = desc.Format;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;
        device->CreateShaderResourceView(screenTex_, &srvDesc, &screenSrv_);
        texW_ = w; texH_ = h;
    }

    // Upload pixels
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (SUCCEEDED(ctx->Map(screenTex_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        const uint8_t* src = bgra.data();
        uint8_t* dst = static_cast<uint8_t*>(mapped.pData);
        for (int y = 0; y < h; y++)
            memcpy(dst + y * mapped.RowPitch, src + y * w * 4, w * 4);
        ctx->Unmap(screenTex_, 0);
    }
}

int MainWindow::imguiKeyToJavaVk(ImGuiKey key) {
    // Letters A-Z: ImGuiKey_A=512.. Java VK_A=65..
    if (key >= ImGuiKey_A && key <= ImGuiKey_Z)
        return 'A' + (key - ImGuiKey_A);
    // Digits 0-9
    if (key >= ImGuiKey_0 && key <= ImGuiKey_9)
        return '0' + (key - ImGuiKey_0);
    // F1-F12
    if (key >= ImGuiKey_F1 && key <= ImGuiKey_F12)
        return 112 + (key - ImGuiKey_F1);
    // Numpad 0-9
    if (key >= ImGuiKey_Keypad0 && key <= ImGuiKey_Keypad9)
        return 96 + (key - ImGuiKey_Keypad0);
    switch (key) {
        case ImGuiKey_Space:        return 32;
        case ImGuiKey_Enter:        return 10;
        case ImGuiKey_Escape:       return 27;
        case ImGuiKey_Backspace:    return 8;
        case ImGuiKey_Tab:          return 9;
        case ImGuiKey_Delete:       return 127;
        case ImGuiKey_Insert:       return 155;
        case ImGuiKey_Home:         return 36;
        case ImGuiKey_End:          return 35;
        case ImGuiKey_PageUp:       return 33;
        case ImGuiKey_PageDown:     return 34;
        case ImGuiKey_LeftArrow:    return 37;
        case ImGuiKey_RightArrow:   return 39;
        case ImGuiKey_UpArrow:      return 38;
        case ImGuiKey_DownArrow:    return 40;
        case ImGuiKey_LeftShift:
        case ImGuiKey_RightShift:   return 16;
        case ImGuiKey_LeftCtrl:
        case ImGuiKey_RightCtrl:    return 17;
        case ImGuiKey_LeftAlt:
        case ImGuiKey_RightAlt:     return 18;
        case ImGuiKey_CapsLock:     return 20;
        case ImGuiKey_KeypadDecimal:  return 110;
        case ImGuiKey_KeypadAdd:      return 107;
        case ImGuiKey_KeypadSubtract: return 109;
        case ImGuiKey_KeypadMultiply: return 106;
        case ImGuiKey_KeypadDivide:   return 111;
        case ImGuiKey_KeypadEnter:    return 10;
        default: return -1;
    }
}

void MainWindow::tick(ID3D11Device* device, ID3D11DeviceContext* ctx) {
    uploadPendingFrame(device, ctx);
}

void MainWindow::drawScreenWindow(bool* open) {
    if (!screenSrv_) return;

    // Scale down to fit a max display size while preserving aspect ratio
    ImGuiIO& ioRef = ImGui::GetIO();
    const float maxW = ioRef.DisplaySize.x - 490.0f > 100.0f ? ioRef.DisplaySize.x - 490.0f : 100.0f;
    const float maxH = ioRef.DisplaySize.y > 40.0f ? ioRef.DisplaySize.y - 40.0f : 100.0f;
    float scale = 1.0f;
    if (texW_ > 0 && texH_ > 0) {
        float sx = maxW / (float)texW_;
        float sy = maxH / (float)texH_;
        scale = (sx < sy) ? sx : sy;
        if (scale > 1.0f) scale = 1.0f;
    }
    float dispW = texW_ * scale;
    float dispH = texH_ * scale;

    ImGui::SetNextWindowSize(ImVec2(dispW, dispH + 20), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImVec2(490, 0), ImGuiCond_Always);
    if (ImGui::Begin("Remote Screen", open,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoTitleBar)) {

        ImVec2 imagePos = ImGui::GetCursorScreenPos();
        // Draw image via DrawList at scaled size
        ImGui::GetWindowDrawList()->AddImage(
            (ImTextureID)(uintptr_t)screenSrv_,
            imagePos,
            ImVec2(imagePos.x + dispW, imagePos.y + dispH));
        // InvisibleButton captures mouse events and prevents window drag
        ImGui::InvisibleButton("##screen", ImVec2(dispW, dispH));

        // Track hover state (AllowWhenBlockedByActiveItem so other widgets don't steal focus)
        bool hovered = ImGui::IsItemHovered(
            ImGuiHoveredFlags_AllowWhenBlockedByActiveItem |
            ImGuiHoveredFlags_AllowWhenBlockedByPopup);
        bool active  = ImGui::IsItemActive();
        bool inScreen = hovered || active;

        if (inScreen) {
            ImGuiIO& io = ImGui::GetIO();

            // Mouse move: map scaled display coords back to remote screen coords
            int rx = (int)((io.MousePos.x - imagePos.x) / scale);
            int ry = (int)((io.MousePos.y - imagePos.y) / scale);
            rx = rx < 0 ? 0 : (rx >= texW_ ? texW_ - 1 : rx);
            ry = ry < 0 ? 0 : (ry >= texH_ ? texH_ - 1 : ry);
            if (onRemoteMouseMove) onRemoteMouseMove(rx, ry);

            // Mouse buttons: left=1024, middle=2048, right=4096 (Java mask)
            static const int masks[3] = {1024, 2048, 4096};
            for (int i = 0; i < 3; i++) {
                bool down = ImGui::IsMouseDown(i);
                if (down && !mouseButtons_[i]) {
                    if (onRemoteMousePressed) onRemoteMousePressed(masks[i]);
                } else if (!down && mouseButtons_[i]) {
                    if (onRemoteMouseReleased) onRemoteMouseReleased(masks[i]);
                }
                mouseButtons_[i] = down;
            }

            // Mouse wheel
            if (io.MouseWheel != 0.0f) {
                int delta = (int)(io.MouseWheel * 3);
                if (onRemoteMouseWheel) onRemoteMouseWheel(-delta);
            }

            // Keyboard: poll Win32 key state directly (bypasses ImGui focus system)
            for (int vk = 1; vk < 256; vk++) {
                bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
                if (down && !prevKeyStates_[vk]) {
                    int jvk = win32VkToJavaVk(vk);
                    if (jvk >= 0 && onRemoteKeyPressed) onRemoteKeyPressed(jvk);
                } else if (!down && prevKeyStates_[vk]) {
                    int jvk = win32VkToJavaVk(vk);
                    if (jvk >= 0 && onRemoteKeyReleased) onRemoteKeyReleased(jvk);
                }
                prevKeyStates_[vk] = down;
            }
        }

        // When mouse leaves: release held buttons and any stuck keys
        if (!inScreen && mouseInScreen_) {
            static const int masks[3] = {1024, 2048, 4096};
            for (int i = 0; i < 3; i++) {
                if (mouseButtons_[i]) {
                    if (onRemoteMouseReleased) onRemoteMouseReleased(masks[i]);
                    mouseButtons_[i] = false;
                }
            }
            for (int vk = 1; vk < 256; vk++) {
                if (prevKeyStates_[vk]) {
                    int jvk = win32VkToJavaVk(vk);
                    if (jvk >= 0 && onRemoteKeyReleased) onRemoteKeyReleased(jvk);
                    prevKeyStates_[vk] = false;
                }
            }
        }
        mouseInScreen_ = inScreen;
    }
    ImGui::End();
}

int MainWindow::win32VkToJavaVk(int vk) {
    // Letters A-Z
    if (vk >= 'A' && vk <= 'Z') return vk;
    // Digits 0-9
    if (vk >= '0' && vk <= '9') return vk;
    // F1-F12
    if (vk >= VK_F1 && vk <= VK_F12) return 112 + (vk - VK_F1);
    // Numpad 0-9
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return 96 + (vk - VK_NUMPAD0);
    switch (vk) {
        case VK_SPACE:    return 32;
        case VK_RETURN:   return 10;
        case VK_ESCAPE:   return 27;
        case VK_BACK:     return 8;
        case VK_TAB:      return 9;
        case VK_DELETE:   return 127;
        case VK_INSERT:   return 155;
        case VK_HOME:     return 36;
        case VK_END:      return 35;
        case VK_PRIOR:    return 33;
        case VK_NEXT:     return 34;
        case VK_LEFT:     return 37;
        case VK_RIGHT:    return 39;
        case VK_UP:       return 38;
        case VK_DOWN:     return 40;
        case VK_SHIFT:    return 16;
        case VK_LSHIFT:   return 16;
        case VK_RSHIFT:   return 16;
        case VK_CONTROL:  return 17;
        case VK_LCONTROL: return 17;
        case VK_RCONTROL: return 17;
        case VK_MENU:     return 18;
        case VK_LMENU:    return 18;
        case VK_RMENU:    return 18;
        case VK_CAPITAL:  return 20;
        case VK_DECIMAL:  return 110;
        case VK_ADD:      return 107;
        case VK_SUBTRACT: return 109;
        case VK_MULTIPLY: return 106;
        case VK_DIVIDE:   return 111;
        default: return -1;
    }
}
