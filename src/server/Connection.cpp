#include "server/Connection.h"
#include "protocol/RespParser.h"
#include "protocol/RespBuilder.h"
#include "storage/StorageEngine.h"
#include "storage/ExpiryManager.h"
#include "monitoring/StatsManager.h"
#include "persistence/AofLogger.h"
#include "persistence/RdbSnapshotter.h"
#include "utils/Logger.h"
#include <iostream>
#include <thread>
#include <algorithm>

namespace redis_clone {

Connection::Connection(socket_t socket) : socket_(socket) {
    StatsManager::getInstance().addClient();
}

Connection::~Connection() {
    StatsManager::getInstance().removeClient();
    close();
}

void Connection::start() {
    readLoop();
}

void Connection::close() {
    if (socket_ != INVALID_SOCKET) {
#ifdef _WIN32
        closesocket(socket_);
#else
        ::close(socket_);
#endif
        socket_ = INVALID_SOCKET;
    }
}

void Connection::readLoop() {
    char recv_buffer[4096];
    while (socket_ != INVALID_SOCKET) {
        int bytes_received = recv(socket_, recv_buffer, sizeof(recv_buffer), 0);
        if (bytes_received > 0) {
            buffer_.append(recv_buffer, bytes_received);

            while (!buffer_.empty()) {
                auto parsed = RespParser::parse(buffer_);
                if (parsed) {
                    auto [command, bytes_consumed] = *parsed;
                    std::string raw_command = buffer_.substr(0, bytes_consumed);
                    buffer_.erase(0, bytes_consumed);
                    processCommand(command, raw_command);
                } else {
                    break;
                }
            }
        } else if (bytes_received == 0) {
            LOG_INFO("Client disconnected.");
            close();
            break;
        } else {
            LOG_ERROR("Socket receive error.");
            close();
            break;
        }
    }
}

void Connection::sendResponse(const std::string& response) {
    if (socket_ != INVALID_SOCKET) {
        send(socket_, response.c_str(), response.length(), 0);
    }
}

void Connection::processCommand(std::shared_ptr<RespType> command, const std::string& raw_command) {
    if (command->type != RespDataType::ARRAY || command->array_value.empty()) {
        sendResponse(RespBuilder::error("ERR Invalid command format"));
        return;
    }

    auto cmd_name_resp = command->array_value[0];
    if (cmd_name_resp->type != RespDataType::BULK_STRING && cmd_name_resp->type != RespDataType::SIMPLE_STRING) {
        sendResponse(RespBuilder::error("ERR Invalid command format"));
        return;
    }

    std::string cmd_name = cmd_name_resp->string_value;
    std::transform(cmd_name.begin(), cmd_name.end(), cmd_name.begin(), ::toupper);

    std::vector<std::shared_ptr<RespType>> args(command->array_value.begin() + 1, command->array_value.end());
    
    std::string response;
    bool is_write = false;

    StatsManager::getInstance().incrementRequests();

    if (cmd_name == "SET") {
        response = handleSet(args);
        is_write = true;
    } else if (cmd_name == "GET") {
        response = handleGet(args);
    } else if (cmd_name == "DEL") {
        response = handleDel(args);
        is_write = true;
    } else if (cmd_name == "EXISTS") {
        response = handleExists(args);
    } else if (cmd_name == "KEYS") {
        response = handleKeys(args);
    } else if (cmd_name == "FLUSHALL") {
        response = handleFlushall(args);
        is_write = true;
    } else if (cmd_name == "SETEX") {
        response = handleSetex(args);
        is_write = true;
    } else if (cmd_name == "TTL") {
        response = handleTtl(args);
    } else if (cmd_name == "EXPIRE") {
        response = handleExpire(args);
        is_write = true;
    } else if (cmd_name == "PING") {
        response = handlePing(args);
    } else if (cmd_name == "ECHO") {
        response = handleEcho(args);
    } else if (cmd_name == "INFO") {
        response = RespBuilder::bulkString(StatsManager::getInstance().generateInfo());
    } else if (cmd_name == "SAVE") {
        bool success = RdbSnapshotter::getInstance().save();
        response = success ? RespBuilder::simpleString("OK") : RespBuilder::error("ERR Save failed");
    } else if (cmd_name == "BGSAVE") {
        bool success = RdbSnapshotter::getInstance().bgsave();
        response = success ? RespBuilder::simpleString("Background saving started") : RespBuilder::error("ERR Background save already in progress");
    } else {
        response = RespBuilder::error("ERR unknown command '" + cmd_name + "'");
    }

    if (is_write && response[0] != '-') {
        AofLogger::getInstance().logCommand(raw_command);
    }

    sendResponse(response);
}

std::string Connection::handleSet(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() != 2 || args[0]->type != RespDataType::BULK_STRING || args[1]->type != RespDataType::BULK_STRING) {
        return RespBuilder::error("ERR wrong number of arguments for 'set' command");
    }
    StorageEngine::getInstance().set(args[0]->string_value, args[1]->string_value);
    ExpiryManager::getInstance().removeExpire(args[0]->string_value);
    return RespBuilder::simpleString("OK");
}

std::string Connection::handleGet(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() != 1 || args[0]->type != RespDataType::BULK_STRING) {
        return RespBuilder::error("ERR wrong number of arguments for 'get' command");
    }
    long long ttl = ExpiryManager::getInstance().ttl(args[0]->string_value);
    if (ttl == -2) {
        StatsManager::getInstance().incrementCacheMisses();
        return RespBuilder::nullBulkString();
    }
    
    auto val = StorageEngine::getInstance().get(args[0]->string_value);
    if (val) {
        StatsManager::getInstance().incrementCacheHits();
        return RespBuilder::bulkString(*val);
    }
    StatsManager::getInstance().incrementCacheMisses();
    return RespBuilder::nullBulkString();
}

std::string Connection::handleDel(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() != 1 || args[0]->type != RespDataType::BULK_STRING) {
        return RespBuilder::error("ERR wrong number of arguments for 'del' command");
    }
    bool deleted = StorageEngine::getInstance().del(args[0]->string_value);
    ExpiryManager::getInstance().removeExpire(args[0]->string_value);
    return RespBuilder::integer(deleted ? 1 : 0);
}

std::string Connection::handleExists(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() != 1 || args[0]->type != RespDataType::BULK_STRING) {
        return RespBuilder::error("ERR wrong number of arguments for 'exists' command");
    }
    bool exists = StorageEngine::getInstance().exists(args[0]->string_value);
    if (exists && ExpiryManager::getInstance().ttl(args[0]->string_value) == -2) {
        exists = false;
    }
    return RespBuilder::integer(exists ? 1 : 0);
}

std::string Connection::handleKeys(const std::vector<std::shared_ptr<RespType>>& args) {
    auto keys = StorageEngine::getInstance().keys();
    std::vector<std::string> resp_keys;
    for (const auto& k : keys) {
        if (ExpiryManager::getInstance().ttl(k) != -2) {
            resp_keys.push_back(RespBuilder::bulkString(k));
        }
    }
    return RespBuilder::array(resp_keys);
}

std::string Connection::handleFlushall(const std::vector<std::shared_ptr<RespType>>& args) {
    StorageEngine::getInstance().flushall();
    return RespBuilder::simpleString("OK");
}

std::string Connection::handleSetex(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() != 3 || args[0]->type != RespDataType::BULK_STRING || 
        args[1]->type != RespDataType::BULK_STRING || args[2]->type != RespDataType::BULK_STRING) {
        return RespBuilder::error("ERR wrong number of arguments for 'setex' command");
    }
    try {
        int seconds = std::stoi(args[1]->string_value);
        StorageEngine::getInstance().set(args[0]->string_value, args[2]->string_value);
        ExpiryManager::getInstance().setExpire(args[0]->string_value, seconds);
        return RespBuilder::simpleString("OK");
    } catch (...) {
        return RespBuilder::error("ERR value is not an integer or out of range");
    }
}

std::string Connection::handleTtl(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() != 1 || args[0]->type != RespDataType::BULK_STRING) {
        return RespBuilder::error("ERR wrong number of arguments for 'ttl' command");
    }
    long long ttl = ExpiryManager::getInstance().ttl(args[0]->string_value);
    if (ttl == -2) return RespBuilder::integer(-2); 
    if (!StorageEngine::getInstance().exists(args[0]->string_value)) return RespBuilder::integer(-2);
    return RespBuilder::integer(ttl);
}

std::string Connection::handleExpire(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() != 2 || args[0]->type != RespDataType::BULK_STRING || args[1]->type != RespDataType::BULK_STRING) {
        return RespBuilder::error("ERR wrong number of arguments for 'expire' command");
    }
    try {
        int seconds = std::stoi(args[1]->string_value);
        if (!StorageEngine::getInstance().exists(args[0]->string_value)) {
            return RespBuilder::integer(0);
        }
        ExpiryManager::getInstance().setExpire(args[0]->string_value, seconds);
        return RespBuilder::integer(1);
    } catch (...) {
        return RespBuilder::error("ERR value is not an integer or out of range");
    }
}

std::string Connection::handlePing(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() > 1) {
        return RespBuilder::error("ERR wrong number of arguments for 'ping' command");
    }
    if (args.size() == 1) {
        return RespBuilder::bulkString(args[0]->string_value);
    }
    return RespBuilder::simpleString("PONG");
}

std::string Connection::handleEcho(const std::vector<std::shared_ptr<RespType>>& args) {
    if (args.size() != 1 || args[0]->type != RespDataType::BULK_STRING) {
        return RespBuilder::error("ERR wrong number of arguments for 'echo' command");
    }
    return RespBuilder::bulkString(args[0]->string_value);
}

} // namespace redis_clone
