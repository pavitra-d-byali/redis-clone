#include "server/TcpServer.h"
#include "server/Connection.h"
#include "utils/Logger.h"
#include <iostream>

#ifdef _WIN32
#pragma comment(lib, "Ws2_32.lib")
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace redis_clone {

TcpServer::TcpServer(const std::string& host, int port, size_t thread_count)
    : host_(host), port_(port), server_socket_(INVALID_SOCKET), running_(false), thread_pool_(thread_count) {
    
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        LOG_ERROR("WSAStartup failed.");
        exit(EXIT_FAILURE);
    }
#endif
}

TcpServer::~TcpServer() {
    stop();
#ifdef _WIN32
    WSACleanup();
#endif
}

void TcpServer::start() {
    server_socket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket_ == INVALID_SOCKET) {
        LOG_ERROR("Failed to create socket.");
        return;
    }

    int opt = 1;
#ifdef _WIN32
    setsockopt(server_socket_, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
    setsockopt(server_socket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_port = htons(port_);
#ifdef _WIN32
    address.sin_addr.s_addr = inet_addr(host_.c_str());
#else
    inet_pton(AF_INET, host_.c_str(), &address.sin_addr);
#endif

    if (bind(server_socket_, (struct sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        LOG_ERROR("Bind failed.");
        return;
    }

    if (listen(server_socket_, SOMAXCONN) == SOCKET_ERROR) {
        LOG_ERROR("Listen failed.");
        return;
    }

    running_ = true;
    LOG_INFO("Server started on " + host_ + ":" + std::to_string(port_));

    while (running_) {
        sockaddr_in client_addr;
#ifdef _WIN32
        int client_addr_len = sizeof(client_addr);
#else
        socklen_t client_addr_len = sizeof(client_addr);
#endif
        socket_t client_socket = accept(server_socket_, (struct sockaddr*)&client_addr, &client_addr_len);
        
        if (client_socket == INVALID_SOCKET) {
            if (running_) {
                LOG_ERROR("Accept failed.");
            }
            break;
        }

        LOG_INFO("New client connected.");
        
        auto connection = std::make_shared<Connection>(client_socket);
        thread_pool_.enqueue([connection]() {
            connection->start();
        });
    }
}

void TcpServer::stop() {
    if (running_) {
        running_ = false;
        if (server_socket_ != INVALID_SOCKET) {
#ifdef _WIN32
            closesocket(server_socket_);
#else
            ::close(server_socket_);
#endif
            server_socket_ = INVALID_SOCKET;
        }
        LOG_INFO("Server stopped.");
    }
}

} // namespace redis_clone
