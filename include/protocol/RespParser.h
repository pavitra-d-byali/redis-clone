#pragma once
#include "RespType.h"
#include <optional>
#include <string_view>

namespace redis_clone {

class RespParser {
public:
    // Parses a RESP message from a string view.
    // Returns the parsed object and the number of bytes consumed.
    // If the message is incomplete, returns std::nullopt.
    static std::optional<std::pair<std::shared_ptr<RespType>, size_t>> parse(std::string_view data);

private:
    static std::optional<std::pair<std::shared_ptr<RespType>, size_t>> parseSimpleString(std::string_view data);
    static std::optional<std::pair<std::shared_ptr<RespType>, size_t>> parseError(std::string_view data);
    static std::optional<std::pair<std::shared_ptr<RespType>, size_t>> parseInteger(std::string_view data);
    static std::optional<std::pair<std::shared_ptr<RespType>, size_t>> parseBulkString(std::string_view data);
    static std::optional<std::pair<std::shared_ptr<RespType>, size_t>> parseArray(std::string_view data);
    
    static size_t findCRLF(std::string_view data);
};

} // namespace redis_clone
