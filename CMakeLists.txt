cmake_minimum_required(VERSION 3.15)
project(RedisClone VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_definitions(WIN32_LEAN_AND_MEAN)
add_compile_definitions(_WINSOCK_DEPRECATED_NO_WARNINGS)

# Create include directories
include_directories(include)

# Gather source files
set(SOURCES
    src/main.cpp
    src/utils/Logger.cpp
    src/protocol/RespParser.cpp
    src/protocol/RespBuilder.cpp
    src/storage/StorageEngine.cpp
    src/storage/ExpiryManager.cpp
    src/server/TcpServer.cpp
    src/server/Connection.cpp
    src/cache/LruCache.cpp
    src/persistence/AofLogger.cpp
    src/persistence/RdbSnapshotter.cpp
    src/monitoring/StatsManager.cpp
    src/replication/ReplicationManager.cpp
)

add_executable(redis-clone ${SOURCES})

# Threads
find_package(Threads REQUIRED)
target_link_libraries(redis-clone PRIVATE Threads::Threads)

# Windows Sockets
if(WIN32)
    target_link_libraries(redis-clone PRIVATE ws2_32)
endif()
