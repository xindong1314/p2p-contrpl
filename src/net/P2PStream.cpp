#include "P2PStream.h"
#include <stdexcept>
#include <cstring>

P2PStream::P2PStream(TcpSocket& sock) : sock_(sock) {}

// Big-endian helpers
uint32_t P2PStream::hton32(uint32_t v) {
    return ((v & 0xFF000000u) >> 24) |
           ((v & 0x00FF0000u) >>  8) |
           ((v & 0x0000FF00u) <<  8) |
           ((v & 0x000000FFu) << 24);
}

uint32_t P2PStream::ntoh32(uint32_t v) {
    return hton32(v); // same operation
}

void P2PStream::sendResolution(int width, int height) {
    uint32_t w = hton32((uint32_t)width);
    uint32_t h = hton32((uint32_t)height);
    sock_.sendAll(&w, 4);
    sock_.sendAll(&h, 4);
}

void P2PStream::sendFrame(const uint8_t* jpegData, size_t jpegSize) {
    uint32_t len = hton32((uint32_t)jpegSize);
    sock_.sendAll(&len, 4);
    sock_.sendAll(jpegData, jpegSize);
}

bool P2PStream::recvResolution(int& width, int& height) {
    uint32_t w, h;
    if (!sock_.recvAll(&w, 4)) return false;
    if (!sock_.recvAll(&h, 4)) return false;
    width  = (int)ntoh32(w);
    height = (int)ntoh32(h);
    return true;
}

bool P2PStream::recvFrame(std::vector<uint8_t>& buf) {
    uint32_t lenNet;
    if (!sock_.recvAll(&lenNet, 4)) return false;
    uint32_t len = ntoh32(lenNet);
    if (len == 0 || len > 32 * 1024 * 1024) return false; // sanity check
    buf.resize(len);
    return sock_.recvAll(buf.data(), len);
}
