#pragma once

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
typedef SOCKET socket_t;
#else
typedef int socket_t;
#define INVALID_SOCKET -1
#endif

#include "utils/ThreadPool.h"
#include <string>
#include <atomic>

namespace redis_clone {

class TcpServer {
public:
    TcpServer(const std::string& host, int port, size_t thread_count = 4);
    ~TcpServer();

    void start();
    void stop();

private:
    std::string host_;
    int port_;
    socket_t server_socket_;
    std::atomic<bool> running_;
    ThreadPool thread_pool_;
};

} // namespace redis_clone
