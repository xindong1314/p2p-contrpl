#include "TcpSocket.h"
#include <stdexcept>
#include <string>

#pragma comment(lib, "ws2_32.lib")

void TcpSocket::wsaStartup() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        throw std::runtime_error("WSAStartup failed");
}

void TcpSocket::wsaCleanup() {
    WSACleanup();
}

TcpSocket::TcpSocket() : sock_(INVALID_SOCKET) {}

TcpSocket::TcpSocket(SOCKET s) : sock_(s) {}

TcpSocket::~TcpSocket() {
    close();
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : sock_(other.sock_), lineBuf_(std::move(other.lineBuf_)) {
    other.sock_ = INVALID_SOCKET;
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        close();
        sock_ = other.sock_;
        lineBuf_ = std::move(other.lineBuf_);
        other.sock_ = INVALID_SOCKET;
    }
    return *this;
}

void TcpSocket::connect(const std::string& host, uint16_t port) {
    // Resolve host (supports both IP addresses and hostnames)
    addrinfo hints{};
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* res = nullptr;
    std::string portStr = std::to_string(port);
    int rc = getaddrinfo(host.c_str(), portStr.c_str(), &hints, &res);
    if (rc != 0)
        throw std::runtime_error("getaddrinfo failed for '" + host + "': " + std::to_string(rc));

    sock_ = ::socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sock_ == INVALID_SOCKET) {
        freeaddrinfo(res);
        throw std::runtime_error("socket() failed");
    }

    if (::connect(sock_, res->ai_addr, (int)res->ai_addrlen) == SOCKET_ERROR) {
        int err = WSAGetLastError();
        freeaddrinfo(res);
        close();
        throw std::runtime_error("connect() to " + host + ":" + portStr +
                                  " failed, WSA error: " + std::to_string(err));
    }
    freeaddrinfo(res);
    setNoDelay(true);
}
void TcpSocket::listen(uint16_t port) {
    sock_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock_ == INVALID_SOCKET)
        throw std::runtime_error("socket() failed");

    int reuse = 1;
    setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock_, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        int err = WSAGetLastError();
        close();
        throw std::runtime_error("bind() failed: " + std::to_string(err));
    }
    if (::listen(sock_, 1) == SOCKET_ERROR) {
        int err = WSAGetLastError();
        close();
        throw std::runtime_error("listen() failed: " + std::to_string(err));
    }
}

TcpSocket TcpSocket::accept() {
    sockaddr_in clientAddr{};
    int addrLen = sizeof(clientAddr);
    SOCKET client = ::accept(sock_, (sockaddr*)&clientAddr, &addrLen);
    if (client == INVALID_SOCKET)
        throw std::runtime_error("accept() failed: " + std::to_string(WSAGetLastError()));
    TcpSocket s(client);
    s.setNoDelay(true);
    return s;
}

void TcpSocket::sendAll(const void* buf, size_t len) {
    const char* ptr = static_cast<const char*>(buf);
    size_t remaining = len;
    while (remaining > 0) {
        int sent = ::send(sock_, ptr, (int)remaining, 0);
        if (sent == SOCKET_ERROR)
            throw std::runtime_error("send() failed: " + std::to_string(WSAGetLastError()));
        ptr += sent;
        remaining -= sent;
    }
}

bool TcpSocket::recvAll(void* buf, size_t len) {
    char* ptr = static_cast<char*>(buf);
    size_t remaining = len;
    while (remaining > 0) {
        int got = ::recv(sock_, ptr, (int)remaining, 0);
        if (got <= 0) return false;
        ptr += got;
        remaining -= got;
    }
    return true;
}
bool TcpSocket::readLine(std::string& out) {
    // Read byte by byte into lineBuf_ until '\n'
    while (true) {
        size_t pos = lineBuf_.find('\n');
        if (pos != std::string::npos) {
            out = lineBuf_.substr(0, pos);
            // strip trailing \r if present
            if (!out.empty() && out.back() == '\r')
                out.pop_back();
            lineBuf_.erase(0, pos + 1);
            return true;
        }
        char tmp[256];
        int got = ::recv(sock_, tmp, sizeof(tmp), 0);
        if (got <= 0) return false;
        lineBuf_.append(tmp, got);
    }
}

void TcpSocket::sendLine(const std::string& line) {
    std::string msg = line + "\n";
    sendAll(msg.data(), msg.size());
}

void TcpSocket::close() {
    if (sock_ != INVALID_SOCKET) {
        ::closesocket(sock_);
        sock_ = INVALID_SOCKET;
    }
}

void TcpSocket::setNoDelay(bool enable) {
    int flag = enable ? 1 : 0;
    setsockopt(sock_, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(flag));
}

void TcpSocket::setRecvBuf(int size) {
    setsockopt(sock_, SOL_SOCKET, SO_RCVBUF, (char*)&size, sizeof(size));
}

