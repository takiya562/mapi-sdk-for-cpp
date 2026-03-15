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

// Parsed RPCHEADEREXT
struct RpcHeaderExt {
    uint16_t version;
    uint16_t flags;
    uint16_t size;
    uint16_t sizeActual;
};

// Parsed Payload
struct RopPayload {
    uint16_t ropSize;
    std::vector<uint8_t> ropsList;
    uint32_t serverObjectHandle;
};

// Execute Response common part
struct ExecuteResponse {
    std::string commonResponse;     // HTTP层公共响应（MetaTags + AdditionalHeaders）
    uint32_t statusCode;
    uint32_t errorCode;
    uint32_t flags;
    std::vector<uint8_t> ropBuffer; // 响应的RopBuffer
};

// Logon RopsList parsed result
struct LogonRopsListResponse {
    uint8_t ropId;
    uint8_t outputHandleIndex;
    uint32_t returnValue;
    uint8_t logonFlags;
    // FolderIds (104 bytes) - skipped
    uint8_t responseFlags;
    std::vector<uint8_t> mailboxGuid;  // 16 bytes
    uint16_t replId;
    std::vector<uint8_t> replGuid;     // 16 bytes
    // LogonTime, GwartTime, StoreState - ignored
};

} // namespace mapi
