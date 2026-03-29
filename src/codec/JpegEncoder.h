#pragma once
#include <cstdint>
#include <vector>
#include <turbojpeg.h>

class JpegEncoder {
public:
    JpegEncoder();
    ~JpegEncoder();

    // Encode BGRA pixels to JPEG.
    // quality: 1-100, subsampling: TJSAMP_420 recommended.
    // Returns false on failure.
    bool encode(const uint8_t* bgra, int width, int height,
                int quality, std::vector<uint8_t>& outJpeg);

private:
    tjhandle handle_ = nullptr;
};
