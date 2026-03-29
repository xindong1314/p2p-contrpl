#include "JpegDecoder.h"
#include <stdexcept>

JpegDecoder::JpegDecoder() {
    handle_ = tjInitDecompress();
    if (!handle_)
        throw std::runtime_error("tjInitDecompress failed");
}

JpegDecoder::~JpegDecoder() {
    if (handle_) tjDestroy(handle_);
}

bool JpegDecoder::decode(const uint8_t* jpegData, size_t jpegSize,
                          int& width, int& height,
                          std::vector<uint8_t>& outBgra) {
    int jpegSubsamp, jpegColorspace;
    int ret = tjDecompressHeader3(handle_,
        jpegData, (unsigned long)jpegSize,
        &width, &height, &jpegSubsamp, &jpegColorspace);
    if (ret != 0) return false;

    outBgra.resize((size_t)width * height * 4);

    ret = tjDecompress2(handle_,
        jpegData,
        (unsigned long)jpegSize,
        outBgra.data(),
        width,
        0,       // pitch
        height,
        TJPF_BGRA,
        0);

    return ret == 0;
}
