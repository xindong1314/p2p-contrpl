#pragma once
#include <cstdint>
#include <vector>
#include <stdexcept>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

struct CapturedFrame {
    std::vector<uint8_t> bgra;  // raw BGRA pixels
    int width = 0;
    int height = 0;
};

class DxgiCapture {
public:
    DxgiCapture();
    ~DxgiCapture();

    // Initialize DXGI Desktop Duplication on the primary monitor
    void init();
    void release();

    // Capture next frame. Returns false on timeout (no change).
    // Throws on ACCESS_LOST (caller should call release()+init()).
    bool captureFrame(CapturedFrame& frame, int timeoutMs = 5);

    int width() const  { return width_; }
    int height() const { return height_; }

private:
    ComPtr<ID3D11Device>             device_;
    ComPtr<ID3D11DeviceContext>      context_;
    ComPtr<IDXGIOutputDuplication>   duplication_;
    ComPtr<ID3D11Texture2D>          stagingTex_;
    int width_ = 0;
    int height_ = 0;
    bool initialized_ = false;

    void createStagingTexture();
};
