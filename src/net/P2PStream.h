#pragma once
#include "TcpSocket.h"
#include <vector>
#include <cstdint>

// Handles the binary P2P wire protocol:
//   Resolution handshake: 4-byte big-endian width, 4-byte big-endian height
//   Frame stream: 4-byte big-endian JPEG length, then JPEG bytes
class P2PStream {
public:
    explicit P2PStream(TcpSocket& sock);

    // --- Controlled side (sender) ---
    // Send resolution header once at connection start
    void sendResolution(int width, int height);
    // Send one JPEG frame
    void sendFrame(const uint8_t* jpegData, size_t jpegSize);

    // --- Controller side (receiver) ---
    // Receive resolution header
    bool recvResolution(int& width, int& height);
    // Receive one JPEG frame into buffer
    // Returns false if connection closed
    bool recvFrame(std::vector<uint8_t>& buf);

private:
    TcpSocket& sock_;

    static uint32_t hton32(uint32_t v);
    static uint32_t ntoh32(uint32_t v);
};
