#pragma once
#include <string>
#include <vector>
#include <memory>

namespace redis_clone {

enum class RespDataType {
    SIMPLE_STRING,
    ERR_STRING,
    INTEGER,
    BULK_STRING,
    ARRAY,
    NULL_BULK_STRING
};

struct RespType {
    RespDataType type;
    std::string string_value;
    long long integer_value = 0;
    std::vector<std::shared_ptr<RespType>> array_value;
};

} // namespace redis_clone
