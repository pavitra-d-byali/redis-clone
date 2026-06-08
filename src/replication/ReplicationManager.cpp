#include "replication/ReplicationManager.h"
#include "utils/Logger.h"

namespace redis_clone {

void ReplicationManager::replicaOf(const std::string& host, int port) {
    is_replica_ = true;
    master_host_ = host;
    master_port_ = port;
    LOG_INFO("Configured as replica of " + host + ":" + std::to_string(port));
}

void ReplicationManager::forwardCommand(const std::string& raw_resp) {
    if (!is_replica_) {
        // Forward to connected replicas
    }
}

} // namespace redis_clone
