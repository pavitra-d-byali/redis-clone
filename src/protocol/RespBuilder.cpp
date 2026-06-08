#include "protocol/RespBuilder.h"

namespace redis_clone {

std::string RespBuilder::simpleString(const std::string& s) {
    return "+" + s + "\r\n";
}

std::string RespBuilder::error(const std::string& err) {
    return "-" + err + "\r\n";
}

std::string RespBuilder::integer(long long num) {
    return ":" + std::to_string(num) + "\r\n";
}

std::string RespBuilder::bulkString(const std::string& s) {
    return "$" + std::to_string(s.length()) + "\r\n" + s + "\r\n";
}

std::string RespBuilder::nullBulkString() {
    return "$-1\r\n";
}

std::string RespBuilder::array(const std::vector<std::string>& elements) {
    std::string res = "*" + std::to_string(elements.size()) + "\r\n";
    for (const auto& el : elements) {
        res += el; // We assume el is already serialized RESP
    }
    return res;
}

} // namespace redis_clone
