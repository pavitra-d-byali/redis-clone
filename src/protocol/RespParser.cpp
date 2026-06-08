#include "protocol/RespParser.h"
#include <charconv>

namespace redis_clone {

size_t RespParser::findCRLF(std::string_view data) {
    return data.find("\r\n");
}

std::optional<std::pair<std::shared_ptr<RespType>, size_t>> RespParser::parse(std::string_view data) {
    if (data.empty()) return std::nullopt;

    char prefix = data[0];
    switch (prefix) {
        case '+': return parseSimpleString(data);
        case '-': return parseError(data);
        case ':': return parseInteger(data);
        case '$': return parseBulkString(data);
        case '*': return parseArray(data);
        default: return std::nullopt; // Invalid type
    }
}

std::optional<std::pair<std::shared_ptr<RespType>, size_t>> RespParser::parseSimpleString(std::string_view data) {
    size_t crlf = findCRLF(data);
    if (crlf == std::string_view::npos) return std::nullopt;

    auto resp = std::make_shared<RespType>();
    resp->type = RespDataType::SIMPLE_STRING;
    resp->string_value = std::string(data.substr(1, crlf - 1));
    return std::make_pair(resp, crlf + 2);
}

std::optional<std::pair<std::shared_ptr<RespType>, size_t>> RespParser::parseError(std::string_view data) {
    size_t crlf = findCRLF(data);
    if (crlf == std::string_view::npos) return std::nullopt;

    auto resp = std::make_shared<RespType>();
    resp->type = RespDataType::ERR_STRING;
    resp->string_value = std::string(data.substr(1, crlf - 1));
    return std::make_pair(resp, crlf + 2);
}

std::optional<std::pair<std::shared_ptr<RespType>, size_t>> RespParser::parseInteger(std::string_view data) {
    size_t crlf = findCRLF(data);
    if (crlf == std::string_view::npos) return std::nullopt;

    auto resp = std::make_shared<RespType>();
    resp->type = RespDataType::INTEGER;
    std::string_view int_str = data.substr(1, crlf - 1);
    std::from_chars(int_str.data(), int_str.data() + int_str.size(), resp->integer_value);
    return std::make_pair(resp, crlf + 2);
}

std::optional<std::pair<std::shared_ptr<RespType>, size_t>> RespParser::parseBulkString(std::string_view data) {
    size_t crlf1 = findCRLF(data);
    if (crlf1 == std::string_view::npos) return std::nullopt;

    std::string_view len_str = data.substr(1, crlf1 - 1);
    long long length = 0;
    std::from_chars(len_str.data(), len_str.data() + len_str.size(), length);

    if (length == -1) {
        auto resp = std::make_shared<RespType>();
        resp->type = RespDataType::NULL_BULK_STRING;
        return std::make_pair(resp, crlf1 + 2);
    }

    if (data.size() < crlf1 + 2 + length + 2) return std::nullopt;

    auto resp = std::make_shared<RespType>();
    resp->type = RespDataType::BULK_STRING;
    resp->string_value = std::string(data.substr(crlf1 + 2, length));
    return std::make_pair(resp, crlf1 + 2 + length + 2);
}

std::optional<std::pair<std::shared_ptr<RespType>, size_t>> RespParser::parseArray(std::string_view data) {
    size_t crlf1 = findCRLF(data);
    if (crlf1 == std::string_view::npos) return std::nullopt;

    std::string_view len_str = data.substr(1, crlf1 - 1);
    long long count = 0;
    std::from_chars(len_str.data(), len_str.data() + len_str.size(), count);

    if (count == -1) {
        auto resp = std::make_shared<RespType>();
        resp->type = RespDataType::ARRAY;
        return std::make_pair(resp, crlf1 + 2);
    }

    auto resp = std::make_shared<RespType>();
    resp->type = RespDataType::ARRAY;
    size_t offset = crlf1 + 2;

    for (long long i = 0; i < count; ++i) {
        auto item_opt = parse(data.substr(offset));
        if (!item_opt) return std::nullopt;

        resp->array_value.push_back(item_opt->first);
        offset += item_opt->second;
    }

    return std::make_pair(resp, offset);
}

} // namespace redis_clone
