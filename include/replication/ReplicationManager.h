#pragma once

#include <string>

namespace redis_clone {

class ReplicationManager {
public:
    static ReplicationManager& getInstance() {
        static ReplicationManager instance;
        return instance;
    }

    void replicaOf(const std::string& host, int port);
    void forwardCommand(const std::string& raw_resp);

private:
    ReplicationManager() = default;
    ~ReplicationManager() = default;
    
    bool is_replica_ = false;
    std::string master_host_;
    int master_port_ = 0;
};

} // namespace redis_clone
