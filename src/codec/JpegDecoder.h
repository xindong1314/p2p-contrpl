#pragma once
#include <cstdint>
#include <vector>
#include <turbojpeg.h>

class JpegDecoder {
public:
    JpegDecoder();
    ~JpegDecoder();

    // Decode JPEG bytes to BGRA pixels.
    // outBgra is resized to width*height*4.
    // Returns false on failure.
    bool decode(const uint8_t* jpegData, size_t jpegSize,
                int& width, int& height,
                std::vector<uint8_t>& outBgra);

private:
    tjhandle handle_ = nullptr;
};
