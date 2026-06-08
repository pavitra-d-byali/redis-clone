#pragma once
#include "RespType.h"
#include <string>
#include <vector>

namespace redis_clone {

class RespBuilder {
public:
    static std::string simpleString(const std::string& s);
    static std::string error(const std::string& err);
    static std::string integer(long long num);
    static std::string bulkString(const std::string& s);
    static std::string nullBulkString();
    static std::string array(const std::vector<std::string>& elements);
};

} // namespace redis_clone
