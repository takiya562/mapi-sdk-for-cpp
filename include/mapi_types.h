#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mapi {

// MAPI Result Codes
enum class MAPIResult : uint32_t {
    SUCCESS = 0,
    FAIL = 0x80004005,
    E_INVALID_PARAMETER = 0x80070057,
    E_NETWORK_ERROR = 0x800704CF,
    E_AUTH_FAILED = 0x80070005
};

// Connect Response Structure
struct ConnectResponse {
    std::string commonResponse;  // 公共响应部分（多行文本）
    uint32_t statusCode;
    uint32_t errorCode;
    uint32_t pollsMax;
    uint32_t retryCount;
    uint32_t retryDelay;
    std::string dnPrefix;
    std::wstring displayName;
};

// Logon Response Structure
struct LogonResponse {
    std::string commonResponse;
    std::vector<uint8_t> rawBody;  // 原始二进制响应体，后续按需解析
};

} // namespace mapi
