#pragma once
#include <string>
#include <cstdint>
#include <stdexcept>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

class TcpSocket {
public:
    TcpSocket();
    explicit TcpSocket(SOCKET s);  // take ownership of existing socket
    ~TcpSocket();

    // Non-copyable
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    // Movable
    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    // Connect to host:port (blocking)
    void connect(const std::string& host, uint16_t port);

    // Listen on port, return accepted connection socket
    void listen(uint16_t port);
    TcpSocket accept();

    // Send exactly 'len' bytes (loops on partial sends)
    void sendAll(const void* buf, size_t len);

    // Receive exactly 'len' bytes (loops on partial recvs)
    // Returns false if connection closed
    bool recvAll(void* buf, size_t len);

    // Read a newline-terminated line (UTF-8)
    // Returns false if connection closed
    bool readLine(std::string& out);

    // Send a string followed by '\n'
    void sendLine(const std::string& line);

    void close();
    bool isValid() const { return sock_ != INVALID_SOCKET; }
    SOCKET raw() const { return sock_; }

    // Set socket options
    void setNoDelay(bool enable);
    void setRecvBuf(int size);

    // Winsock init/cleanup (call once per process)
    static void wsaStartup();
    static void wsaCleanup();

private:
    SOCKET sock_ = INVALID_SOCKET;
    std::string lineBuf_;  // internal buffer for readLine
};
