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
    std::vector<uint32_t> serverObjectHandleTable;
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

// Property Type enumeration
enum class PtypType : uint16_t {
    PtypUnspecified       = 0x0000,
    PtypNull              = 0x0001,
    PtypInteger16         = 0x0002,
    PtypInteger32         = 0x0003,
    PtypFloating32        = 0x0004,
    PtypFloating64        = 0x0005,
    PtypCurrency          = 0x0006,
    PtypFloatingTime      = 0x0007,
    PtypErrorCode         = 0x000A,
    PtypBoolean           = 0x000B,
    PtypObject            = 0x000D,
    PtypInteger64         = 0x0014,
    PtypString8           = 0x001E,
    PtypString            = 0x001F,
    PtypTime              = 0x0040,
    PtypGuid              = 0x0048,
    PtypServerId          = 0x00FB,
    PtypRestriction       = 0x00FD,
    PtypRuleAction        = 0x00FE,
    PtypBinary            = 0x0102,
    PtypMultipleInteger16     = 0x1002,
    PtypMultipleInteger32     = 0x1003,
    PtypMultipleFloating32    = 0x1004,
    PtypMultipleFloating64    = 0x1005,
    PtypMultipleFloatingTime  = 0x1007,
    PtypMultipleInteger64     = 0x1014,
    PtypMultipleString8       = 0x101E,
    PtypMultipleString        = 0x101F,
    PtypMultipleTime          = 0x1040,
    PtypMultipleBinary        = 0x1102
};

// Property Tag
struct PropertyTag {
    PtypType propertyType;
    uint16_t propertyId;
};

// GetPropertiesSpecific response RopsList parsed result
struct GetPropertiesSpecificRopsListResponse {
    uint8_t ropId;
    uint8_t inputHandleIndex;
    uint32_t returnValue;
	uint8_t flag;
    std::vector<uint8_t> rowData;  // raw property data
};

// TypedString - used in OpenMessage response
// StringType: 0x00=no string present, 0x01=empty string, 0x02=null-terminated 8-bit, 0x03=null-terminated 8-bit reduced, 0x04=null-terminated Unicode
struct TypedString {
    uint8_t stringType;
    std::vector<uint8_t> value;
};

// OpenMessage response RopsList parsed result
struct OpenMessageRopsListResponse {
    uint8_t ropId;
    uint8_t outputHandleIndex;
    uint32_t returnValue;
    bool hasNamedProperties;
    TypedString subjectPrefix;
    TypedString normalizedSubject;
    uint16_t recipientCount;
    // ColumnCount, RecipientColumns, RowCount, RecipientRows - ignored
};

// GetAttachmentTable response RopsList parsed result
struct GetAttachmentTableRopsListResponse {
    uint8_t ropId;
    uint8_t outputHandleIndex;
    uint32_t returnValue;
};

// TableStatus enumeration
enum class TableStatus : uint8_t {
    TBLSTAT_COMPLETE       = 0x00,
    TBLSTAT_SORTING        = 0x09,
    TBLSTAT_SORT_ERROR     = 0x0A,
    TBLSTAT_SETTING_COLS   = 0x0B,
    TBLSTAT_SETCOL_ERROR   = 0x0D,
    TBLSTAT_RESTRICTING    = 0x0E,
    TBLSTAT_RESTRICT_ERROR = 0x0F
};

// SetColumns response RopsList parsed result
struct SetColumnsRopsListResponse {
    uint8_t ropId;
    uint8_t inputHandleIndex;
    uint32_t returnValue;
    TableStatus tableStatus;
};

// Bookmark enumeration (used in QueryRows response Origin field)
enum class Bookmark : uint8_t {
    BOOKMARK_BEGINNING  = 0x00,
    BOOKMARK_CURRENT    = 0x01,
    BOOKMARK_END        = 0x02
};

// QueryRows response RopsList parsed result
struct QueryRowsRopsListResponse {
    uint8_t ropId;
    uint8_t inputHandleIndex;
    uint32_t returnValue;
    Bookmark origin;
    uint16_t rowCount;
    std::vector<uint8_t> rowData;  // PropertyRow list as raw binary
};

// OpenAttachment response RopsList parsed result
struct OpenAttachmentRopsListResponse {
    uint8_t ropId;
    uint8_t outputHandleIndex;
    uint32_t returnValue;
};

// OpenStream response RopsList parsed result
struct OpenStreamRopsListResponse {
    uint8_t ropId;
    uint8_t outputHandleIndex;
    uint32_t returnValue;
    uint32_t streamSize;
};

struct ReadStreamRopsListResponse {
	uint8_t ropId;
	uint8_t inputHandleIndex;
	uint32_t returnValue;
	uint16_t dataSize;
	std::vector<uint8_t> data;
};

} // namespace mapi
