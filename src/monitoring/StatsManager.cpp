#include "monitoring/StatsManager.h"
#include "cache/LruCache.h"

namespace redis_clone {

StatsManager::StatsManager() {
    start_time_ = std::chrono::steady_clock::now();
}

void StatsManager::incrementRequests() { total_requests_++; }
void StatsManager::incrementCacheHits() { cache_hits_++; }
void StatsManager::incrementCacheMisses() { cache_misses_++; }
void StatsManager::addClient() { active_clients_++; }
void StatsManager::removeClient() { active_clients_--; }

std::string StatsManager::generateInfo() {
    auto now = std::chrono::steady_clock::now();
    auto uptime_sec = std::chrono::duration_cast<std::chrono::seconds>(now - start_time_).count();
    
    std::string info;
    info += "# Server\r\n";
    info += "uptime_in_seconds:" + std::to_string(uptime_sec) + "\r\n";
    info += "uptime_in_days:" + std::to_string(uptime_sec / 86400) + "\r\n";
    
    info += "\r\n# Clients\r\n";
    info += "connected_clients:" + std::to_string(active_clients_.load()) + "\r\n";
    
    info += "\r\n# Memory\r\n";
    info += "used_memory:" + std::to_string(LruCache::getInstance().getMemoryUsage()) + "\r\n";
    
    info += "\r\n# Stats\r\n";
    info += "total_commands_processed:" + std::to_string(total_requests_.load()) + "\r\n";
    info += "keyspace_hits:" + std::to_string(cache_hits_.load()) + "\r\n";
    info += "keyspace_misses:" + std::to_string(cache_misses_.load()) + "\r\n";
    
    return info;
}

} // namespace redis_clone
