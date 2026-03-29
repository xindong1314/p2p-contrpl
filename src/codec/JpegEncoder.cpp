#include "JpegEncoder.h"
#include <stdexcept>
#include <cstring>

JpegEncoder::JpegEncoder() {
    handle_ = tjInitCompress();
    if (!handle_)
        throw std::runtime_error("tjInitCompress failed");
}

JpegEncoder::~JpegEncoder() {
    if (handle_) tjDestroy(handle_);
}

bool JpegEncoder::encode(const uint8_t* bgra, int width, int height,
                          int quality, std::vector<uint8_t>& outJpeg) {
    uint8_t* jpegBuf = nullptr;
    unsigned long jpegSize = 0;

    int ret = tjCompress2(handle_,
        bgra,
        width,
        0,       // pitch = 0 means width * pixelSize
        height,
        TJPF_BGRA,
        &jpegBuf,
        &jpegSize,
        TJSAMP_420,
        quality,
        0);

    if (ret != 0) {
        if (jpegBuf) tjFree(jpegBuf);
        return false;
    }

    outJpeg.assign(jpegBuf, jpegBuf + jpegSize);
    tjFree(jpegBuf);
    return true;
}
