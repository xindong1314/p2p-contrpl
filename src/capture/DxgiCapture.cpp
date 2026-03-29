#include "DxgiCapture.h"
#include <stdexcept>
#include <cstring>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

DxgiCapture::DxgiCapture() {}
DxgiCapture::~DxgiCapture() { release(); }

void DxgiCapture::init() {
    // Create D3D11 device
    D3D_FEATURE_LEVEL featureLevel;
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
        0, nullptr, 0, D3D11_SDK_VERSION,
        &device_, &featureLevel, &context_);
    if (FAILED(hr))
        throw std::runtime_error("D3D11CreateDevice failed");

    // Get DXGI device -> adapter -> output
    ComPtr<IDXGIDevice> dxgiDevice;
    hr = device_.As(&dxgiDevice);
    if (FAILED(hr)) throw std::runtime_error("QueryInterface IDXGIDevice failed");

    ComPtr<IDXGIAdapter> adapter;
    hr = dxgiDevice->GetParent(__uuidof(IDXGIAdapter), &adapter);
    if (FAILED(hr)) throw std::runtime_error("GetParent IDXGIAdapter failed");

    ComPtr<IDXGIOutput> output;
    hr = adapter->EnumOutputs(0, &output);
    if (FAILED(hr)) throw std::runtime_error("EnumOutputs failed");

    DXGI_OUTPUT_DESC outputDesc;
    output->GetDesc(&outputDesc);
    width_  = outputDesc.DesktopCoordinates.right  - outputDesc.DesktopCoordinates.left;
    height_ = outputDesc.DesktopCoordinates.bottom - outputDesc.DesktopCoordinates.top;

    ComPtr<IDXGIOutput1> output1;
    hr = output.As(&output1);
    if (FAILED(hr)) throw std::runtime_error("QueryInterface IDXGIOutput1 failed");

    hr = output1->DuplicateOutput(device_.Get(), &duplication_);
    if (FAILED(hr)) throw std::runtime_error("DuplicateOutput failed");

    createStagingTexture();
    initialized_ = true;
}

void DxgiCapture::createStagingTexture() {
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width_;
    desc.Height = height_;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    HRESULT hr = device_->CreateTexture2D(&desc, nullptr, &stagingTex_);
    if (FAILED(hr)) throw std::runtime_error("CreateTexture2D staging failed");
}
void DxgiCapture::release() {
    stagingTex_.Reset();
    duplication_.Reset();
    context_.Reset();
    device_.Reset();
    initialized_ = false;
}

bool DxgiCapture::captureFrame(CapturedFrame& frame, int timeoutMs) {
    if (!initialized_) throw std::runtime_error("DxgiCapture not initialized");

    DXGI_OUTDUPL_FRAME_INFO frameInfo{};
    ComPtr<IDXGIResource> resource;

    HRESULT hr = duplication_->AcquireNextFrame(timeoutMs, &frameInfo, &resource);
    if (hr == DXGI_ERROR_WAIT_TIMEOUT) {
        return false;  // no new frame
    }
    if (hr == DXGI_ERROR_ACCESS_LOST) {
        release();
        throw std::runtime_error("DXGI_ERROR_ACCESS_LOST");
    }
    if (FAILED(hr)) {
        throw std::runtime_error("AcquireNextFrame failed");
    }

    // Copy desktop texture to staging
    ComPtr<ID3D11Texture2D> desktopTex;
    hr = resource.As(&desktopTex);
    if (SUCCEEDED(hr)) {
        context_->CopyResource(stagingTex_.Get(), desktopTex.Get());
    }
    duplication_->ReleaseFrame();

    if (FAILED(hr)) throw std::runtime_error("QueryInterface ID3D11Texture2D failed");

    // Map staging texture to CPU memory
    D3D11_MAPPED_SUBRESOURCE mapped{};
    hr = context_->Map(stagingTex_.Get(), 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(hr)) throw std::runtime_error("Map staging texture failed");

    frame.width  = width_;
    frame.height = height_;
    frame.bgra.resize((size_t)width_ * height_ * 4);

    // Copy row by row (mapped.RowPitch may be padded)
    const uint8_t* src = static_cast<const uint8_t*>(mapped.pData);
    uint8_t* dst = frame.bgra.data();
    for (int y = 0; y < height_; y++) {
        memcpy(dst + (size_t)y * width_ * 4,
               src + (size_t)y * mapped.RowPitch,
               (size_t)width_ * 4);
    }

    context_->Unmap(stagingTex_.Get(), 0);
    return true;
}

