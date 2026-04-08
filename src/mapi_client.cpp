#include "mapi_client.h"
#include <curl/curl.h>
#include <cstring>
#include <random>
#include <sstream>
#include <iomanip>

namespace mapi {

// Callback function for libcurl to write response data
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t totalSize = size * nmemb;
    std::vector<uint8_t>* buffer = static_cast<std::vector<uint8_t>*>(userp);
    
    const uint8_t* data = static_cast<const uint8_t*>(contents);
    buffer->insert(buffer->end(), data, data + totalSize);
    
    return totalSize;
}

MAPIClient::MAPIClient()
    : m_curl(nullptr)
    , m_clientInfoCounter(0)
    , m_requestIdCounter(0)
    , m_clientApplication("MAPI-SDK-CPP/1.0")
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
    m_curl = curl_easy_init();
    
    // Enable cookie engine - libcurl will automatically store and send cookies
    if (m_curl) {
        curl_easy_setopt(m_curl, CURLOPT_COOKIEFILE, "");
    }
    
    // Generate GUIDs for this client instance
    m_clientGuid = GenerateGUID();
    m_sessionGuid = GenerateGUID();
}

MAPIClient::~MAPIClient() {
    if (m_curl) {
        curl_easy_cleanup(m_curl);
    }
    curl_global_cleanup();
}

MAPIResult MAPIClient::Initialize(const std::string& domain,
                                 const std::string& username,
                                 const std::string& password,
                                 const std::string& serverUrl) {
    if (domain.empty() || username.empty() || password.empty() || serverUrl.empty()) {
        return MAPIResult::E_INVALID_PARAMETER;
    }
    
    m_domain = domain;
    m_username = username;
    m_password = password;
    m_serverUrl = serverUrl;
    
    return MAPIResult::SUCCESS;
}

void MAPIClient::SetClientApplication(const std::string& clientApp) {
    m_clientApplication = clientApp;
}

std::string MAPIClient::GenerateGUID() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    std::uniform_int_distribution<> dis2(8, 11);
    
    std::stringstream ss;
    ss << std::hex << std::uppercase;
    ss << "{";
    
    for (int i = 0; i < 8; i++) ss << dis(gen);
    ss << "-";
    for (int i = 0; i < 4; i++) ss << dis(gen);
    ss << "-4"; // Version 4 UUID
    for (int i = 0; i < 3; i++) ss << dis(gen);
    ss << "-";
    ss << dis2(gen); // Variant
    for (int i = 0; i < 3; i++) ss << dis(gen);
    ss << "-";
    for (int i = 0; i < 12; i++) ss << dis(gen);
    
    ss << "}";
    return ss.str();
}

void MAPIClient::BuildHeaders(const std::string& requestType, ::curl_slist** headers) {
    // Content-Type
    *headers = curl_slist_append(*headers, "Content-Type: application/mapi-http");
    
    // X-ClientInfo
    std::string clientInfo = "X-ClientInfo: " + m_clientGuid + ":" + 
                            std::to_string(++m_clientInfoCounter);
    *headers = curl_slist_append(*headers, clientInfo.c_str());
    
    // X-RequestId
    std::string requestId = "X-RequestId: " + m_sessionGuid + ":" + 
                           std::to_string(++m_requestIdCounter);
    *headers = curl_slist_append(*headers, requestId.c_str());
    
    // X-ClientApplication
    std::string clientApp = "X-ClientApplication: " + m_clientApplication;
    *headers = curl_slist_append(*headers, clientApp.c_str());
    
    // X-RequestType
    std::string reqType = "X-RequestType: " + requestType;
    *headers = curl_slist_append(*headers, reqType.c_str());
}

std::vector<uint8_t> MAPIClient::BuildConnectRequest(const std::string& userDN) {
    std::vector<uint8_t> buffer;
    
    // 1. UserDN (ASCII string, no null terminator)
    buffer.insert(buffer.end(), userDN.begin(), userDN.end());
    
    // 2. Flag (4 bytes): 0x00000000
    uint32_t flag = 0x00000000;
    buffer.push_back(flag & 0xFF);
    buffer.push_back((flag >> 8) & 0xFF);
    buffer.push_back((flag >> 16) & 0xFF);
    buffer.push_back((flag >> 24) & 0xFF);
    
    // 3. DefaultCodePage (4 bytes): 0x0003A800, little-endian
    buffer.push_back(0x00);
    buffer.push_back(0xA8);
    buffer.push_back(0x03);
    buffer.push_back(0x00);
    
    // 4. LcidSort (4 bytes): 0x00080400, little-endian
    buffer.push_back(0x00);
    buffer.push_back(0x04);
    buffer.push_back(0x08);
    buffer.push_back(0x00);
    
    // 5. LcidString (4 bytes): 0x00080400, little-endian
    buffer.push_back(0x00);
    buffer.push_back(0x04);
    buffer.push_back(0x08);
    buffer.push_back(0x00);
    
    // 6. AuxiliaryBufferSize (4 bytes): 0x00000000
    uint32_t auxSize = 0x00000000;
    buffer.push_back(auxSize & 0xFF);
    buffer.push_back((auxSize >> 8) & 0xFF);
    buffer.push_back((auxSize >> 16) & 0xFF);
    buffer.push_back((auxSize >> 24) & 0xFF);
    
    // 7. AuxiliaryBuffer (1 byte): 0x00
    buffer.push_back(0x00);
    
    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildExecuteRequest(const std::vector<uint8_t>& ropBuffer, uint32_t flags, uint32_t maxRopOut) {
    std::vector<uint8_t> buffer;

    // 1. Flags (4 bytes): fixed value 0x03000000
    buffer.push_back(flags & 0xFF);
    buffer.push_back((flags >> 8) & 0xFF);
    buffer.push_back((flags >> 16) & 0xFF);
    buffer.push_back((flags >> 24) & 0xFF);

    // 2. RopBufferSize (4 bytes, little-endian)
    uint32_t ropSize = static_cast<uint32_t>(ropBuffer.size());
    buffer.push_back(ropSize & 0xFF);
    buffer.push_back((ropSize >> 8) & 0xFF);
    buffer.push_back((ropSize >> 16) & 0xFF);
    buffer.push_back((ropSize >> 24) & 0xFF);

    // 3. RopBuffer
    buffer.insert(buffer.end(), ropBuffer.begin(), ropBuffer.end());

    // 4. MaxRopOut (4 bytes): fixed value 0x07800000
    buffer.push_back(maxRopOut & 0xFF);
    buffer.push_back((maxRopOut >> 8) & 0xFF);
    buffer.push_back((maxRopOut >> 16) & 0xFF);
    buffer.push_back((maxRopOut >> 24) & 0xFF);

    // 5. AuxiliaryBufferSize (4 bytes): 0x00000000
    uint32_t auxSize = 0x00000000;
    buffer.push_back(auxSize & 0xFF);
    buffer.push_back((auxSize >> 8) & 0xFF);
    buffer.push_back((auxSize >> 16) & 0xFF);
    buffer.push_back((auxSize >> 24) & 0xFF);

    // 6. AuxiliaryBuffer (1 byte): 0x00
    buffer.push_back(0x00);

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildRopBuffer(const std::vector<uint8_t>& payload) {
    std::vector<uint8_t> buffer;

    // 1. RPCHEADEREXT
    // 1.1 Version (2 bytes): fixed 0x0000
    buffer.push_back(0x00);
    buffer.push_back(0x00);

    // 1.2 Flags (2 bytes): fixed 0x0400 - last header, no compression, no encoding
    buffer.push_back(0x04);
    buffer.push_back(0x00);

    // 1.3 Size (2 bytes, little-endian): payload length
    uint16_t payloadSize = static_cast<uint16_t>(payload.size());
    buffer.push_back(payloadSize & 0xFF);
    buffer.push_back((payloadSize >> 8) & 0xFF);

    // 1.4 SizeActual (2 bytes, little-endian): same as Size (no compression)
    buffer.push_back(payloadSize & 0xFF);
    buffer.push_back((payloadSize >> 8) & 0xFF);

    // 2. Payload
    buffer.insert(buffer.end(), payload.begin(), payload.end());

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildPayload(const std::vector<uint8_t>& ropsList,
                                              const std::vector<uint32_t>& serverObjectHandleTable) {
    std::vector<uint8_t> buffer;

    // 1. RopSize (2 bytes, little-endian): size of RopSize(2) + RopsList
    uint16_t ropSize = static_cast<uint16_t>(2 + ropsList.size());
    buffer.push_back(ropSize & 0xFF);
    buffer.push_back((ropSize >> 8) & 0xFF);

    // 2. RopsList
    buffer.insert(buffer.end(), ropsList.begin(), ropsList.end());

    // 3. ServerObjectHandleTable (array of 4-byte unsigned integers, little-endian)
    for (uint32_t handle : serverObjectHandleTable) {
        buffer.push_back(handle & 0xFF);
        buffer.push_back((handle >> 8) & 0xFF);
        buffer.push_back((handle >> 16) & 0xFF);
        buffer.push_back((handle >> 24) & 0xFF);
    }

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildLogonRopsList(const std::string& essdn,
                                                    uint8_t logonId,
                                                    uint8_t outputHandleIndex) {
    std::vector<uint8_t> buffer;

    // 1. RopId (1 byte): fixed 0xFE
    buffer.push_back(0xFE);

    // 2. LogonId (1 byte)
    buffer.push_back(logonId);

    // 3. OutputHandleIndex (1 byte)
    buffer.push_back(outputHandleIndex);

    // 4. LogonFlags (1 byte): fixed 0x01 - private mailbox
    buffer.push_back(0x01);

    // 5. OpenFlags (4 bytes): fixed 0x0C040021
    buffer.push_back(0x0C);
    buffer.push_back(0x04);
    buffer.push_back(0x00);
    buffer.push_back(0x21);

    // 6. StoreState (4 bytes): fixed 0x00000000
    buffer.push_back(0x00);
    buffer.push_back(0x00);
    buffer.push_back(0x00);
    buffer.push_back(0x00);

    // 7. EssdnSize (2 bytes, little-endian): length of Essdn including null terminator
    uint16_t essdnSize = static_cast<uint16_t>(essdn.size() + 1);
    buffer.push_back(essdnSize & 0xFF);
    buffer.push_back((essdnSize >> 8) & 0xFF);

    // 8. Essdn (null-terminated ASCII string)
    buffer.insert(buffer.end(), essdn.begin(), essdn.end());
    buffer.push_back(0x00);

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildGetPropertiesSpecificRopsList(uint8_t logonId,
                                                                   uint8_t inputHandleIndex,
                                                                   const std::vector<PropertyTag>& propertyTags) {
    std::vector<uint8_t> buffer;

    // 1. RopId (1 byte): fixed 0x07
    buffer.push_back(0x07);

    // 2. LogonId (1 byte)
    buffer.push_back(logonId);

    // 3. InputHandleIndex (1 byte)
    buffer.push_back(inputHandleIndex);

    // 4. PropertySizeLimit (2 bytes): fixed 0x0000
    buffer.push_back(0x00);
    buffer.push_back(0x00);

    // 5. WantUnicode (2 bytes): fixed 0x0000
    buffer.push_back(0x00);
    buffer.push_back(0x00);

    // 6. PropertyTagCount (2 bytes, little-endian)
    uint16_t tagCount = static_cast<uint16_t>(propertyTags.size());
    buffer.push_back(tagCount & 0xFF);
    buffer.push_back((tagCount >> 8) & 0xFF);

    // 7. PropertyTags array
    for (const auto& tag : propertyTags) {
        // PropertyType (2 bytes, little-endian)
        uint16_t propType = static_cast<uint16_t>(tag.propertyType);
        buffer.push_back(propType & 0xFF);
        buffer.push_back((propType >> 8) & 0xFF);

        // PropertyId (2 bytes, little-endian)
        buffer.push_back(tag.propertyId & 0xFF);
        buffer.push_back((tag.propertyId >> 8) & 0xFF);
    }

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildOpenMessageRopsList(uint8_t logonId,
                                                         uint8_t inputHandleIndex,
                                                         uint8_t outputHandleIndex,
                                                         const std::vector<uint8_t>& folderId,
                                                         const std::vector<uint8_t>& messageId) {
    std::vector<uint8_t> buffer;

    // 1. RopId (1 byte): fixed 0x03
    buffer.push_back(0x03);

    // 2. LogonId (1 byte)
    buffer.push_back(logonId);

    // 3. InputHandleIndex (1 byte)
    buffer.push_back(inputHandleIndex);

    // 4. OutputHandleIndex (1 byte)
    buffer.push_back(outputHandleIndex);

    // 5. CodePageId (2 bytes): fixed 0xFF0F
    buffer.push_back(0xFF);
    buffer.push_back(0x0F);

    // 6. FolderId (8 bytes)
    buffer.insert(buffer.end(), folderId.begin(), folderId.end());

    // 7. OpenModeFlags (1 byte): fixed 0x00
    buffer.push_back(0x00);

    // 8. MessageId (8 bytes)
    buffer.insert(buffer.end(), messageId.begin(), messageId.end());

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildGetAttachmentTableRopsList(uint8_t logonId,
                                                                uint8_t inputHandleIndex,
                                                                uint8_t outputHandleIndex) {
    std::vector<uint8_t> buffer;

    // 1. RopId (1 byte): fixed 0x21
    buffer.push_back(0x21);

    // 2. LogonId (1 byte)
    buffer.push_back(logonId);

    // 3. InputHandleIndex (1 byte)
    buffer.push_back(inputHandleIndex);

    // 4. OutputHandleIndex (1 byte)
    buffer.push_back(outputHandleIndex);

    // 5. TableFlags (1 byte): Standard, fixed 0x00
    buffer.push_back(0x00);

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildSetColumnsRopsList(uint8_t logonId,
                                                        uint8_t inputHandleIndex,
                                                        const std::vector<PropertyTag>& propertyTags) {
    std::vector<uint8_t> buffer;

    // 1. RopId (1 byte): fixed 0x12
    buffer.push_back(0x12);

    // 2. LogonId (1 byte)
    buffer.push_back(logonId);

    // 3. InputHandleIndex (1 byte)
    buffer.push_back(inputHandleIndex);

    // 4. SetColumnsFlags (1 byte): fixed 0x00
    buffer.push_back(0x00);

    // 5. PropertyTagCount (2 bytes, little-endian)
    uint16_t tagCount = static_cast<uint16_t>(propertyTags.size());
    buffer.push_back(tagCount & 0xFF);
    buffer.push_back((tagCount >> 8) & 0xFF);

    // 6. PropertyTags array
    for (const auto& tag : propertyTags) {
        uint16_t propType = static_cast<uint16_t>(tag.propertyType);
        buffer.push_back(propType & 0xFF);
        buffer.push_back((propType >> 8) & 0xFF);

        buffer.push_back(tag.propertyId & 0xFF);
        buffer.push_back((tag.propertyId >> 8) & 0xFF);
    }

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildQueryRowsRopsList(uint8_t logonId,
                                                       uint8_t inputHandleIndex) {
    std::vector<uint8_t> buffer;

    // 1. RopId (1 byte): fixed 0x15
    buffer.push_back(0x15);

    // 2. LogonId (1 byte)
    buffer.push_back(logonId);

    // 3. InputHandleIndex (1 byte)
    buffer.push_back(inputHandleIndex);

    // 4. QueryRowsFlags (1 byte): fixed 0x00
    buffer.push_back(0x00);

    // 5. ForwardRead (1 byte): fixed 0x01
    buffer.push_back(0x01);

    // 6. RowCount (2 bytes): fixed 0xFFFF
    buffer.push_back(0xFF);
    buffer.push_back(0xFF);

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildOpenAttachmentRopsList(uint8_t logonId,
                                                            uint8_t inputHandleIndex,
                                                            uint8_t outputHandleIndex,
                                                            uint32_t attachmentId) {
    std::vector<uint8_t> buffer;

    // 1. RopId (1 byte): fixed 0x22
    buffer.push_back(0x22);

    // 2. LogonId (1 byte)
    buffer.push_back(logonId);

    // 3. InputHandleIndex (1 byte)
    buffer.push_back(inputHandleIndex);

    // 4. OutputHandleIndex (1 byte)
    buffer.push_back(outputHandleIndex);

    // 5. OpenAttachmentFlags (1 byte): fixed 0x01
    buffer.push_back(0x01);

    // 6. AttachmentID (4 bytes, little-endian)
    buffer.push_back(attachmentId & 0xFF);
    buffer.push_back((attachmentId >> 8) & 0xFF);
    buffer.push_back((attachmentId >> 16) & 0xFF);
    buffer.push_back((attachmentId >> 24) & 0xFF);

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildOpenStreamRopsList(uint8_t logonId,
                                                        uint8_t inputHandleIndex,
                                                        uint8_t outputHandleIndex,
                                                        const PropertyTag& propertyTag) {
    std::vector<uint8_t> buffer;

    // 1. RopId (1 byte): fixed 0x2B
    buffer.push_back(0x2B);

    // 2. LogonId (1 byte)
    buffer.push_back(logonId);

    // 3. InputHandleIndex (1 byte)
    buffer.push_back(inputHandleIndex);

    // 4. OutputHandleIndex (1 byte)
    buffer.push_back(outputHandleIndex);

    // 5. PropertyTag (4 bytes): PropertyType(2 LE) + PropertyId(2 LE)
    uint16_t propType = static_cast<uint16_t>(propertyTag.propertyType);
    buffer.push_back(propType & 0xFF);
    buffer.push_back((propType >> 8) & 0xFF);
    buffer.push_back(propertyTag.propertyId & 0xFF);
    buffer.push_back((propertyTag.propertyId >> 8) & 0xFF);

    // 6. OpenModeFlags (1 byte): fixed 0x00
    buffer.push_back(0x00);

    return buffer;
}

std::vector<uint8_t> MAPIClient::BuildReadStreamRopsList(uint8_t logonId, uint8_t inputHandleIndex, uint32_t maximumByteCount) {
	std::vector<uint8_t> buffer;

	// 1. RopId (1 byte): fixed 0x2C
	buffer.push_back(0x2C);

	// 2. LogonId (1 byte)
	buffer.push_back(logonId);

	// 3. InputHandleIndex
	buffer.push_back(inputHandleIndex);

	// 4. ByteCount (2 bytes)
	uint16_t byteCount = 0xBABE;
	buffer.push_back(byteCount & 0xFF);
	buffer.push_back((byteCount >> 8) & 0xFF);

	// 5. MaximumByteCount (4 bytes)
	buffer.push_back(maximumByteCount & 0xFF);
	buffer.push_back((maximumByteCount >> 8) & 0xFF);
	buffer.push_back((maximumByteCount >> 16) & 0xFF);
	buffer.push_back((maximumByteCount >> 24) & 0xFF);

	return buffer;
}

size_t MAPIClient::ParseCommonResponse(const std::vector<uint8_t>& responseData,
                                      std::string& commonResponse) {
    commonResponse.clear();
    size_t offset = 0;
    
    while (offset < responseData.size()) {
        // Find the end of current line (0x0D 0x0A)
        size_t lineStart = offset;
        while (offset + 1 < responseData.size()) {
            if (responseData[offset] == 0x0D && responseData[offset + 1] == 0x0A) {
                break;
            }
            offset++;
        }
        
        // Extract line content (excluding 0x0D0A)
        std::string line(responseData.begin() + lineStart, responseData.begin() + offset);
        
        // Skip past 0x0D0A
        if (offset + 1 < responseData.size()) {
            offset += 2;
        }
        
        // Empty line means end of common part
        if (line.empty()) {
            break;
        }
        
        if (!commonResponse.empty()) {
            commonResponse += "\r\n";
        }
        commonResponse += line;
    }
    
    return offset;
}

MAPIResult MAPIClient::ParseConnectResponse(const std::vector<uint8_t>& responseData,
                                           ConnectResponse& response) {
    // Step 1: Parse common response part
    size_t offset = ParseCommonResponse(responseData, response.commonResponse);
    
    // Step 2: Parse binary body
    if (responseData.size() - offset < 20) {
        return MAPIResult::FAIL;
    }
    
    // 1. StatusCode (4 bytes, little-endian)
    response.statusCode = responseData[offset] |
                         (responseData[offset + 1] << 8) |
                         (responseData[offset + 2] << 16) |
                         (responseData[offset + 3] << 24);
    offset += 4;
    
    // 2. ErrorCode (4 bytes, little-endian)
    response.errorCode = responseData[offset] |
                        (responseData[offset + 1] << 8) |
                        (responseData[offset + 2] << 16) |
                        (responseData[offset + 3] << 24);
    offset += 4;
    
    // 3. PollsMax (4 bytes, little-endian)
    response.pollsMax = responseData[offset] |
                       (responseData[offset + 1] << 8) |
                       (responseData[offset + 2] << 16) |
                       (responseData[offset + 3] << 24);
    offset += 4;
    
    // 4. RetryCount (4 bytes, little-endian)
    response.retryCount = responseData[offset] |
                         (responseData[offset + 1] << 8) |
                         (responseData[offset + 2] << 16) |
                         (responseData[offset + 3] << 24);
    offset += 4;
    
    // 5. RetryDelay (4 bytes, little-endian)
    response.retryDelay = responseData[offset] |
                         (responseData[offset + 1] << 8) |
                         (responseData[offset + 2] << 16) |
                         (responseData[offset + 3] << 24);
    offset += 4;
    
    // 6. DnPrefix (null-terminated ASCII string)
    std::string dnPrefix;
    while (offset < responseData.size() && responseData[offset] != 0x00) {
        dnPrefix.push_back(static_cast<char>(responseData[offset]));
        offset++;
    }
    offset++; // Skip null terminator
    response.dnPrefix = dnPrefix;
    
    // 7. DisplayName (null-terminated Unicode string)
    std::wstring displayName;
    while (offset + 1 < responseData.size()) {
        wchar_t wch = responseData[offset] | (responseData[offset + 1] << 8);
        if (wch == 0x0000) {
            break;
        }
        displayName.push_back(wch);
        offset += 2;
    }
    response.displayName = displayName;
    
    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::SendRequest(const std::string& requestType,
                                  const std::vector<uint8_t>& requestBody,
                                  std::vector<uint8_t>& responseBuffer) {
    if (!m_curl) {
        return MAPIResult::FAIL;
    }

    // Build headers
    ::curl_slist* headers = nullptr;
    BuildHeaders(requestType, &headers);

    // Configure CURL
    std::string credentials = m_domain + "\\" + m_username + ":" + m_password;
    curl_easy_setopt(m_curl, CURLOPT_URL, m_serverUrl.c_str());
    curl_easy_setopt(m_curl, CURLOPT_HTTPAUTH, CURLAUTH_NEGOTIATE);
    curl_easy_setopt(m_curl, CURLOPT_USERPWD, credentials.c_str());
    curl_easy_setopt(m_curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(m_curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(m_curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(m_curl, CURLOPT_POST, 1L);
    curl_easy_setopt(m_curl, CURLOPT_POSTFIELDS, requestBody.data());
    curl_easy_setopt(m_curl, CURLOPT_POSTFIELDSIZE, requestBody.size());

    // Setup response buffer
    responseBuffer.clear();
    curl_easy_setopt(m_curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(m_curl, CURLOPT_WRITEDATA, &responseBuffer);

    // Perform request
    CURLcode res = curl_easy_perform(m_curl);

    // Cleanup headers
    curl_slist_free_all(headers);

    if (res != CURLE_OK) {
        return MAPIResult::E_NETWORK_ERROR;
    }

    // Check HTTP status code
    long httpCode = 0;
    curl_easy_getinfo(m_curl, CURLINFO_RESPONSE_CODE, &httpCode);
    if (httpCode != 200) {
        return MAPIResult::E_AUTH_FAILED;
    }

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::Connect(const std::string& userDN, ConnectResponse& response) {
    if (userDN.empty()) {
        return MAPIResult::E_INVALID_PARAMETER;
    }

    std::vector<uint8_t> requestBody = BuildConnectRequest(userDN);
    std::vector<uint8_t> responseBuffer;

    MAPIResult result = SendRequest("Connect", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseConnectResponse(responseBuffer, response);
}

MAPIResult MAPIClient::Logon(const std::string& essdn, uint8_t logonId,
                            uint8_t outputHandleIndex,
                            const std::vector<uint32_t>& serverObjectHandleTable,
                            ExecuteResponse& response) {
    if (essdn.empty()) {
        return MAPIResult::E_INVALID_PARAMETER;
    }

    // Build: ropsList -> payload -> ropBuffer -> requestBody
    auto ropsList = BuildLogonRopsList(essdn, logonId, outputHandleIndex);
    auto payload = BuildPayload(ropsList, serverObjectHandleTable);
    auto ropBuffer = BuildRopBuffer(payload);
    auto requestBody = BuildExecuteRequest(ropBuffer);

    std::vector<uint8_t> responseBuffer;
    MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::GetPropertiesSpecific(uint8_t logonId, uint8_t inputHandleIndex,
                                            const std::vector<uint32_t>& serverObjectHandleTable,
                                            const std::vector<PropertyTag>& propertyTags,
                                            ExecuteResponse& response) {
    if (propertyTags.empty()) {
        return MAPIResult::E_INVALID_PARAMETER;
    }

    auto ropsList = BuildGetPropertiesSpecificRopsList(logonId, inputHandleIndex, propertyTags);
    auto payload = BuildPayload(ropsList, serverObjectHandleTable);
    auto ropBuffer = BuildRopBuffer(payload);
    auto requestBody = BuildExecuteRequest(ropBuffer);

    std::vector<uint8_t> responseBuffer;
    MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::OpenMessage(uint8_t logonId, uint8_t inputHandleIndex,
                                  uint8_t outputHandleIndex,
                                  const std::vector<uint32_t>& serverObjectHandleTable,
                                  const std::vector<uint8_t>& folderId,
                                  const std::vector<uint8_t>& messageId,
                                  ExecuteResponse& response) {
    if (folderId.size() != 8 || messageId.size() != 8) {
        return MAPIResult::E_INVALID_PARAMETER;
    }

    auto ropsList = BuildOpenMessageRopsList(logonId, inputHandleIndex,
                                            outputHandleIndex, folderId, messageId);
    auto payload = BuildPayload(ropsList, serverObjectHandleTable);
    auto ropBuffer = BuildRopBuffer(payload);
    auto requestBody = BuildExecuteRequest(ropBuffer);

    std::vector<uint8_t> responseBuffer;
    MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::GetAttachmentTable(uint8_t logonId, uint8_t inputHandleIndex,
                                         uint8_t outputHandleIndex,
                                         const std::vector<uint32_t>& serverObjectHandleTable,
                                         ExecuteResponse& response) {
    auto ropsList = BuildGetAttachmentTableRopsList(logonId, inputHandleIndex, outputHandleIndex);
    auto payload = BuildPayload(ropsList, serverObjectHandleTable);
    auto ropBuffer = BuildRopBuffer(payload);
    auto requestBody = BuildExecuteRequest(ropBuffer);

    std::vector<uint8_t> responseBuffer;
    MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::SetColumns(uint8_t logonId, uint8_t inputHandleIndex,
                                 const std::vector<uint32_t>& serverObjectHandleTable,
                                 const std::vector<PropertyTag>& propertyTags,
                                 ExecuteResponse& response) {
    if (propertyTags.empty()) {
        return MAPIResult::E_INVALID_PARAMETER;
    }

    auto ropsList = BuildSetColumnsRopsList(logonId, inputHandleIndex, propertyTags);
    auto payload = BuildPayload(ropsList, serverObjectHandleTable);
    auto ropBuffer = BuildRopBuffer(payload);
    auto requestBody = BuildExecuteRequest(ropBuffer);

    std::vector<uint8_t> responseBuffer;
    MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::QueryRows(uint8_t logonId, uint8_t inputHandleIndex,
                                const std::vector<uint32_t>& serverObjectHandleTable,
                                ExecuteResponse& response) {
    auto ropsList = BuildQueryRowsRopsList(logonId, inputHandleIndex);
    auto payload = BuildPayload(ropsList, serverObjectHandleTable);
    auto ropBuffer = BuildRopBuffer(payload);
    auto requestBody = BuildExecuteRequest(ropBuffer);

    std::vector<uint8_t> responseBuffer;
    MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::OpenAttachment(uint8_t logonId, uint8_t inputHandleIndex,
                                     uint8_t outputHandleIndex,
                                     const std::vector<uint32_t>& serverObjectHandleTable,
                                     uint32_t attachmentId,
                                     ExecuteResponse& response) {
    auto ropsList = BuildOpenAttachmentRopsList(logonId, inputHandleIndex,
                                               outputHandleIndex, attachmentId);
    auto payload = BuildPayload(ropsList, serverObjectHandleTable);
    auto ropBuffer = BuildRopBuffer(payload);
    auto requestBody = BuildExecuteRequest(ropBuffer);

    std::vector<uint8_t> responseBuffer;
    MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::OpenStream(uint8_t logonId, uint8_t inputHandleIndex,
                                 uint8_t outputHandleIndex,
                                 const std::vector<uint32_t>& serverObjectHandleTable,
                                 const PropertyTag& propertyTag,
                                 ExecuteResponse& response) {
    auto ropsList = BuildOpenStreamRopsList(logonId, inputHandleIndex,
                                           outputHandleIndex, propertyTag);
    auto payload = BuildPayload(ropsList, serverObjectHandleTable);
    auto ropBuffer = BuildRopBuffer(payload);
    auto requestBody = BuildExecuteRequest(ropBuffer);

    std::vector<uint8_t> responseBuffer;
    MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
    if (result != MAPIResult::SUCCESS) {
        return result;
    }

    return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::ReadStream(uint8_t logonId,
								 uint8_t inputHandleIndex,
								 uint32_t maximumByteCount,
								 const std::vector<uint32_t>& serverObjectHandleTable,
								 ExecuteResponse& response) {
	auto ropsList = BuildReadStreamRopsList(logonId, inputHandleIndex, maximumByteCount);
	auto payload = BuildPayload(ropsList, serverObjectHandleTable);
	auto ropBuffer = BuildRopBuffer(payload);
	auto requestBody = BuildExecuteRequest(ropBuffer, 0x000000007, maximumByteCount);

	std::vector<uint8_t> responseBuffer;
	MAPIResult result = SendRequest("Execute", requestBody, responseBuffer);
	if (result != MAPIResult::SUCCESS) {
		return result;
	}

	return ParseExecuteResponse(responseBuffer, response);
}

MAPIResult MAPIClient::ParseExecuteResponse(const std::vector<uint8_t>& responseData,
                                            ExecuteResponse& response) {
    // 1. Parse MetaTags and AdditionalHeaders (text lines ending with 0x0D0A, empty line terminates)
    size_t offset = ParseCommonResponse(responseData, response.commonResponse);

    // Need at least 16 bytes for StatusCode + ErrorCode + Flags + RopBufferSize
    if (responseData.size() - offset < 16) {
        return MAPIResult::FAIL;
    }

    // 2. StatusCode (4 bytes, little-endian)
    response.statusCode = responseData[offset] |
                         (responseData[offset + 1] << 8) |
                         (responseData[offset + 2] << 16) |
                         (responseData[offset + 3] << 24);
    offset += 4;

    // 3. ErrorCode (4 bytes, little-endian)
    response.errorCode = responseData[offset] |
                        (responseData[offset + 1] << 8) |
                        (responseData[offset + 2] << 16) |
                        (responseData[offset + 3] << 24);
    offset += 4;

    // 4. Flags (4 bytes): fixed 0x00000000
    response.flags = responseData[offset] |
                    (responseData[offset + 1] << 8) |
                    (responseData[offset + 2] << 16) |
                    (responseData[offset + 3] << 24);
    offset += 4;

    // 5. RopBufferSize (4 bytes, little-endian)
    uint32_t ropBufferSize = responseData[offset] |
                            (responseData[offset + 1] << 8) |
                            (responseData[offset + 2] << 16) |
                            (responseData[offset + 3] << 24);
    offset += 4;

    // 6. RopBuffer
    if (responseData.size() - offset < ropBufferSize) {
        return MAPIResult::FAIL;
    }
    response.ropBuffer.assign(responseData.begin() + offset,
                              responseData.begin() + offset + ropBufferSize);

    // 7 & 8. AuxiliaryBufferSize and AuxiliaryBuffer are ignored

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseResponseRopBuffer(const std::vector<uint8_t>& ropBuffer,
                                              RpcHeaderExt& headerExt,
                                              RopPayload& payload) {
    if (ropBuffer.size() < 8) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RPCHEADEREXT
    // 1.1 Version (2 bytes)
    headerExt.version = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
    offset += 2;

    // 1.2 Flags (2 bytes)
    headerExt.flags = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
    offset += 2;

    // 1.3 Size (2 bytes, little-endian)
    headerExt.size = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
    offset += 2;

    // 1.4 SizeActual (2 bytes, little-endian)
    headerExt.sizeActual = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
    offset += 2;

    // 2. Payload
    if (ropBuffer.size() - offset < headerExt.size) {
        return MAPIResult::FAIL;
    }

    // 2.1 RopSize (2 bytes, little-endian)
    payload.ropSize = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
    offset += 2;

    // 2.2 RopsList (RopSize - 2 bytes, since RopSize includes itself)
    uint16_t ropsListSize = payload.ropSize - 2;
    if (ropBuffer.size() - offset < ropsListSize) {
        return MAPIResult::FAIL;
    }
    payload.ropsList.assign(ropBuffer.begin() + offset,
                           ropBuffer.begin() + offset + ropsListSize);
    offset += ropsListSize;

    // 2.3 ServerObjectHandleTable (remaining bytes, array of 4-byte unsigned integers)
    payload.serverObjectHandleTable.clear();
    while (offset + 3 < ropBuffer.size()) {
        uint32_t handle = ropBuffer[offset] |
                         (ropBuffer[offset + 1] << 8) |
                         (ropBuffer[offset + 2] << 16) |
                         (ropBuffer[offset + 3] << 24);
        payload.serverObjectHandleTable.push_back(handle);
        offset += 4;
    }

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseResponseChainRopBuffers(const std::vector<uint8_t>& ropBuffer,
	std::vector<RpcHeaderExt>& headerExts,
	std::vector<RopPayload>& payloads) {

	size_t ropBufferSize = ropBuffer.size();

	size_t offset = 0;

	while (offset < ropBufferSize) {
		RpcHeaderExt headerExt;
		RopPayload payload;
		// 1. RPCHEADEREXT
	// 1.1 Version (2 bytes)
		headerExt.version = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
		offset += 2;

		// 1.2 Flags (2 bytes)
		headerExt.flags = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
		offset += 2;

		// 1.3 Size (2 bytes, little-endian)
		headerExt.size = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
		offset += 2;

		// 1.4 SizeActual (2 bytes, little-endian)
		headerExt.sizeActual = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
		offset += 2;

		headerExts.push_back(headerExt);

		// 2. Payload
		if (ropBuffer.size() - offset < headerExt.size) {
			return MAPIResult::FAIL;
		}

		// 2.1 RopSize (2 bytes, little-endian)
		payload.ropSize = ropBuffer[offset] | (ropBuffer[offset + 1] << 8);
		offset += 2;

		// 2.2 RopsList (RopSize - 2 bytes, since RopSize includes itself)
		uint16_t ropsListSize = payload.ropSize - 2;
		if (ropBuffer.size() - offset < ropsListSize) {
			return MAPIResult::FAIL;
		}
		payload.ropsList.assign(ropBuffer.begin() + offset,
			ropBuffer.begin() + offset + ropsListSize);
		offset += ropsListSize;

		// 2.3 ServerObjectHandleTable (remaining bytes, array of 4-byte unsigned integers)
		payload.serverObjectHandleTable.clear();
		for (int i = payload.ropSize; i < headerExt.size; i += 4){
			uint32_t handle = ropBuffer[offset] |
				(ropBuffer[offset + 1] << 8) |
				(ropBuffer[offset + 2] << 16) |
				(ropBuffer[offset + 3] << 24);
			payload.serverObjectHandleTable.push_back(handle);
			offset += 4;
		}

		payloads.push_back(payload);
	}

	return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseLogonRopsList(const std::vector<uint8_t>& ropsList,
                                          LogonRopsListResponse& logonResponse) {
    // Minimum size: 1+1+4+1+104+1+16+2+16+8+8+4 = 166 bytes
    if (ropsList.size() < 166) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RopId (1 byte)
    logonResponse.ropId = ropsList[offset];
    offset += 1;

    // 2. OutputHandleIndex (1 byte)
    logonResponse.outputHandleIndex = ropsList[offset];
    offset += 1;

    // 3. ReturnValue (4 bytes)
    logonResponse.returnValue = ropsList[offset] |
                               (ropsList[offset + 1] << 8) |
                               (ropsList[offset + 2] << 16) |
                               (ropsList[offset + 3] << 24);
    offset += 4;

    // 4. LogonFlags (1 byte)
    logonResponse.logonFlags = ropsList[offset];
    offset += 1;

    // 5. FolderIds (104 bytes) - skip
    offset += 104;

    // 6. ResponseFlags (1 byte)
    logonResponse.responseFlags = ropsList[offset];
    offset += 1;

    // 7. MailboxGuid (16 bytes)
    logonResponse.mailboxGuid.assign(ropsList.begin() + offset,
                                    ropsList.begin() + offset + 16);
    offset += 16;

    // 8. ReplId (2 bytes, little-endian)
    logonResponse.replId = ropsList[offset] | (ropsList[offset + 1] << 8);
    offset += 2;

    // 9. ReplGuid (16 bytes)
    logonResponse.replGuid.assign(ropsList.begin() + offset,
                                 ropsList.begin() + offset + 16);
    offset += 16;

    // 10. LogonTime (8 bytes) - ignored
    // 11. GwartTime (8 bytes) - ignored
    // 12. StoreState (4 bytes) - ignored

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseGetPropertiesSpecificRopsList(const std::vector<uint8_t>& ropsList,
                                                         GetPropertiesSpecificRopsListResponse& response) {
    // Minimum: RopId(1) + InputHandleIndex(1) + ReturnValue(4) = 6 bytes
    if (ropsList.size() < 6) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RopId (1 byte)
    response.ropId = ropsList[offset];
    offset += 1;

    // 2. InputHandleIndex (1 byte)
    response.inputHandleIndex = ropsList[offset];
    offset += 1;

    // 3. ReturnValue (4 bytes)
    response.returnValue = ropsList[offset] |
                          (ropsList[offset + 1] << 8) |
                          (ropsList[offset + 2] << 16) |
                          (ropsList[offset + 3] << 24);
    offset += 4;

	response.flag = ropsList[offset];
	offset += 1;

    // 4. RowData (remaining bytes)
    response.rowData.assign(ropsList.begin() + offset, ropsList.end());

    return MAPIResult::SUCCESS;
}

size_t MAPIClient::ParseTypedString(const std::vector<uint8_t>& data, size_t offset,
                                   TypedString& typedString) {
    typedString.stringType = data[offset];
    offset += 1;
    typedString.value.clear();

    switch (typedString.stringType) {
        case 0x00: // No string present
        case 0x01: // Empty string
            break;
        case 0x02: // Null-terminated 8-bit string
        case 0x03: // Null-terminated 8-bit reduced string
            while (offset < data.size() && data[offset] != 0x00) {
                typedString.value.push_back(static_cast<char>(data[offset]));
                offset++;
            }
            if (offset < data.size()) offset++; // Skip null terminator
            break;
        case 0x04: // Null-terminated Unicode string
            while (offset + 1 < data.size()) {
                uint16_t wch = data[offset] | (data[offset + 1] << 8);
				typedString.value.push_back(data[offset]);
				typedString.value.push_back(data[offset + 1]);
				offset += 2;
                if (wch == 0x0000) {
                    break;
                }
            }
            break;
    }

    return offset;
}

MAPIResult MAPIClient::ParseOpenMessageRopsList(const std::vector<uint8_t>& ropsList,
                                                OpenMessageRopsListResponse& response) {
    // Minimum: RopId(1) + OutputHandleIndex(1) + ReturnValue(4) = 6 bytes
    if (ropsList.size() < 6) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RopId (1 byte)
    response.ropId = ropsList[offset];
    offset += 1;

    // 2. OutputHandleIndex (1 byte)
    response.outputHandleIndex = ropsList[offset];
    offset += 1;

    // 3. ReturnValue (4 bytes)
    response.returnValue = ropsList[offset] |
                          (ropsList[offset + 1] << 8) |
                          (ropsList[offset + 2] << 16) |
                          (ropsList[offset + 3] << 24);
    offset += 4;

    if (response.returnValue != 0x00000000) {
        return MAPIResult::FAIL;
    }

    // 4. HasNamedProperties (1 byte)
    response.hasNamedProperties = (ropsList[offset] != 0);
    offset += 1;

    // 5. SubjectPrefix (TypedString)
    offset = ParseTypedString(ropsList, offset, response.subjectPrefix);

    // 6. NormalizedSubject (TypedString)
    offset = ParseTypedString(ropsList, offset, response.normalizedSubject);

    // 7. RecipientCount (2 bytes, little-endian)
    response.recipientCount = ropsList[offset] | (ropsList[offset + 1] << 8);
    offset += 2;

    // 8-11. ColumnCount, RecipientColumns, RowCount, RecipientRows - ignored

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseGetAttachmentTableRopsList(const std::vector<uint8_t>& ropsList,
                                                      GetAttachmentTableRopsListResponse& response) {
    // Minimum: RopId(1) + OutputHandleIndex(1) + ReturnValue(4) = 6 bytes
    if (ropsList.size() < 6) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RopId (1 byte)
    response.ropId = ropsList[offset];
    offset += 1;

    // 2. OutputHandleIndex (1 byte)
    response.outputHandleIndex = ropsList[offset];
    offset += 1;

    // 3. ReturnValue (4 bytes, little-endian)
    response.returnValue = ropsList[offset] |
                          (ropsList[offset + 1] << 8) |
                          (ropsList[offset + 2] << 16) |
                          (ropsList[offset + 3] << 24);

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseSetColumnsRopsList(const std::vector<uint8_t>& ropsList,
                                              SetColumnsRopsListResponse& response) {
    // Minimum: RopId(1) + InputHandleIndex(1) + ReturnValue(4) + TableStatus(1) = 7 bytes
    if (ropsList.size() < 7) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RopId (1 byte)
    response.ropId = ropsList[offset];
    offset += 1;

    // 2. InputHandleIndex (1 byte)
    response.inputHandleIndex = ropsList[offset];
    offset += 1;

    // 3. ReturnValue (4 bytes, little-endian)
    response.returnValue = ropsList[offset] |
                          (ropsList[offset + 1] << 8) |
                          (ropsList[offset + 2] << 16) |
                          (ropsList[offset + 3] << 24);
    offset += 4;

    // 4. TableStatus (1 byte)
    response.tableStatus = static_cast<TableStatus>(ropsList[offset]);

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseQueryRowsRopsList(const std::vector<uint8_t>& ropsList,
                                             QueryRowsRopsListResponse& response) {
    // Minimum: RopId(1) + InputHandleIndex(1) + ReturnValue(4) + Origin(1) + RowCount(2) = 9 bytes
    if (ropsList.size() < 9) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RopId (1 byte)
    response.ropId = ropsList[offset];
    offset += 1;

    // 2. InputHandleIndex (1 byte)
    response.inputHandleIndex = ropsList[offset];
    offset += 1;

    // 3. ReturnValue (4 bytes, little-endian)
    response.returnValue = ropsList[offset] |
                          (ropsList[offset + 1] << 8) |
                          (ropsList[offset + 2] << 16) |
                          (ropsList[offset + 3] << 24);
    offset += 4;

    // 4. Origin (1 byte)
    response.origin = static_cast<Bookmark>(ropsList[offset]);
    offset += 1;

    // 5. RowCount (2 bytes, little-endian)
    response.rowCount = ropsList[offset] | (ropsList[offset + 1] << 8);
    offset += 2;

    // 6. RowData (remaining bytes)
    response.rowData.assign(ropsList.begin() + offset, ropsList.end());

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseOpenAttachmentRopsList(const std::vector<uint8_t>& ropsList,
                                                  OpenAttachmentRopsListResponse& response) {
    // Minimum: RopId(1) + OutputHandleIndex(1) + ReturnValue(4) = 6 bytes
    if (ropsList.size() < 6) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RopId (1 byte)
    response.ropId = ropsList[offset];
    offset += 1;

    // 2. OutputHandleIndex (1 byte)
    response.outputHandleIndex = ropsList[offset];
    offset += 1;

    // 3. ReturnValue (4 bytes, little-endian)
    response.returnValue = ropsList[offset] |
                          (ropsList[offset + 1] << 8) |
                          (ropsList[offset + 2] << 16) |
                          (ropsList[offset + 3] << 24);

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseOpenStreamRopsList(const std::vector<uint8_t>& ropsList,
                                              OpenStreamRopsListResponse& response) {
    // Minimum: RopId(1) + OutputHandleIndex(1) + ReturnValue(4) + StreamSize(4) = 10 bytes
    if (ropsList.size() < 10) {
        return MAPIResult::FAIL;
    }

    size_t offset = 0;

    // 1. RopId (1 byte)
    response.ropId = ropsList[offset];
    offset += 1;

    // 2. OutputHandleIndex (1 byte)
    response.outputHandleIndex = ropsList[offset];
    offset += 1;

    // 3. ReturnValue (4 bytes, little-endian)
    response.returnValue = ropsList[offset] |
                          (ropsList[offset + 1] << 8) |
                          (ropsList[offset + 2] << 16) |
                          (ropsList[offset + 3] << 24);
    offset += 4;

    // 4. StreamSize (4 bytes, little-endian)
    response.streamSize = ropsList[offset] |
                         (ropsList[offset + 1] << 8) |
                         (ropsList[offset + 2] << 16) |
                         (ropsList[offset + 3] << 24);

    return MAPIResult::SUCCESS;
}

MAPIResult MAPIClient::ParseReadStreamRopsList(const std::vector<uint8_t>& ropsList,
	ReadStreamRopsListResponse& response) {

	if (ropsList.size() < 8) {
		return MAPIResult::FAIL;
	}

	size_t offset = 0;

	// 1. RopId (1 byte)
	response.ropId = ropsList[offset];
	offset += 1;

	// 2. InputHandleIndex (1 byte)
	response.inputHandleIndex = ropsList[offset];
	offset += 1;

	// 3. ReturnValue (4 bytes, little-endian)
	response.returnValue = ropsList[offset] |
		(ropsList[offset + 1] << 8) |
		(ropsList[offset + 2] << 16) |
		(ropsList[offset + 3] << 24);

	offset += 4;

	// 4. DataSize (2 bytes, little-endian)
	response.dataSize = ropsList[offset] | (ropsList[offset + 1] << 8);
	offset += 2;

	// 5. Data (DataSize bytes)
	response.data.assign(ropsList.begin() + offset, ropsList.begin() + offset + response.dataSize);

	return MAPIResult::SUCCESS;
}

} // namespace mapi
