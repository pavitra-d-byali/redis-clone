#include "server/TcpServer.h"
#include "storage/ExpiryManager.h"
#include "utils/Logger.h"

int main() {
    using namespace redis_clone;

    LOG_INFO("Starting Redis Clone Server...");

    // Start Expiry Manager
    ExpiryManager::getInstance().start();

    // Start TCP Server
    TcpServer server("0.0.0.0", 6379, 4);
    server.start();

    // Cleanup
    ExpiryManager::getInstance().stop();

    LOG_INFO("Server shut down cleanly.");
    return 0;
}
