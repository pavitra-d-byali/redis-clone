#pragma once

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
typedef int socket_t;
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#endif

#include <string>
#include <vector>
#include <memory>
#include "protocol/RespType.h"

namespace redis_clone {

class Connection : public std::enable_shared_from_this<Connection> {
public:
    explicit Connection(socket_t socket);
    ~Connection();

    void start();
    void close();

private:
    void readLoop();
    void processCommand(std::shared_ptr<RespType> command, const std::string& raw_command);
    void sendResponse(const std::string& response);
    
    std::string handleSet(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleGet(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleDel(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleExists(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleKeys(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleFlushall(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleSetex(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleTtl(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleExpire(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handlePing(const std::vector<std::shared_ptr<RespType>>& args);
    std::string handleEcho(const std::vector<std::shared_ptr<RespType>>& args);

    socket_t socket_;
    std::string buffer_;
};

} // namespace redis_clone
