#pragma once

#include "mapi_types.h"
#include <string>
#include <memory>

// Forward declarations for CURL types
typedef void CURL;
struct curl_slist;

namespace mapi {

class MAPIClient {
public:
    MAPIClient();
    ~MAPIClient();

    // Initialize client with credentials
    MAPIResult Initialize(const std::string& domain,
                         const std::string& username,
                         const std::string& password,
                         const std::string& serverUrl);

    // Connect to Exchange server
    MAPIResult Connect(const std::string& userDN, ConnectResponse& response);

    // Logon to mailbox
    MAPIResult Logon(const std::string& essdn, uint8_t logonId,
                    uint8_t outputHandleIndex,
                    const std::vector<uint32_t>& serverObjectHandleTable,
                    ExecuteResponse& response);

    // GetPropertiesSpecific
    MAPIResult GetPropertiesSpecific(uint8_t logonId, uint8_t inputHandleIndex,
                                    const std::vector<uint32_t>& serverObjectHandleTable,
                                    const std::vector<PropertyTag>& propertyTags,
                                    ExecuteResponse& response);

    // OpenMessage
    MAPIResult OpenMessage(uint8_t logonId, uint8_t inputHandleIndex,
                          uint8_t outputHandleIndex,
                          const std::vector<uint32_t>& serverObjectHandleTable,
                          const std::vector<uint8_t>& folderId,
                          const std::vector<uint8_t>& messageId,
                          ExecuteResponse& response);

    // GetAttachmentTable
    MAPIResult GetAttachmentTable(uint8_t logonId, uint8_t inputHandleIndex,
                                 uint8_t outputHandleIndex,
                                 const std::vector<uint32_t>& serverObjectHandleTable,
                                 ExecuteResponse& response);

    // SetColumns
    MAPIResult SetColumns(uint8_t logonId, uint8_t inputHandleIndex,
                         const std::vector<uint32_t>& serverObjectHandleTable,
                         const std::vector<PropertyTag>& propertyTags,
                         ExecuteResponse& response);

    // QueryRows
    MAPIResult QueryRows(uint8_t logonId, uint8_t inputHandleIndex,
                        const std::vector<uint32_t>& serverObjectHandleTable,
                        ExecuteResponse& response);

    // OpenAttachment
    MAPIResult OpenAttachment(uint8_t logonId, uint8_t inputHandleIndex,
                             uint8_t outputHandleIndex,
                             const std::vector<uint32_t>& serverObjectHandleTable,
                             uint32_t attachmentId,
                             ExecuteResponse& response);

    // OpenStream
    MAPIResult OpenStream(uint8_t logonId, uint8_t inputHandleIndex,
                         uint8_t outputHandleIndex,
                         const std::vector<uint32_t>& serverObjectHandleTable,
                         const PropertyTag& propertyTag,
                         ExecuteResponse& response);

	// ReadStream
	MAPIResult ReadStream(uint8_t logonId,
		uint8_t inputHandleIndex,
		uint32_t maximumByteCount,
		const std::vector<uint32_t>& serverObjectHandleTable,
		ExecuteResponse& response);

	// Parse response RopBuffer into RPCHEADEREXT + Payload
	MAPIResult ParseResponseRopBuffer(const std::vector<uint8_t>& ropBuffer,
		RpcHeaderExt& headerExt,
		RopPayload& payload);

	MAPIResult ParseResponseChainRopBuffers(const std::vector<uint8_t>& ropBuffer,
		std::vector<RpcHeaderExt>& headerExts,
		std::vector<RopPayload>& payloads);

	// Parse Logon response RopsList
	MAPIResult ParseLogonRopsList(const std::vector<uint8_t>& ropsList,
		LogonRopsListResponse& logonResponse);

	// Parse GetPropertiesSpecific response RopsList
	MAPIResult ParseGetPropertiesSpecificRopsList(const std::vector<uint8_t>& ropsList,
		GetPropertiesSpecificRopsListResponse& response);

	// Parse OpenMessage response RopsList
	MAPIResult ParseOpenMessageRopsList(const std::vector<uint8_t>& ropsList,
		OpenMessageRopsListResponse& response);

	// Parse GetAttachmentTable response RopsList
	MAPIResult ParseGetAttachmentTableRopsList(const std::vector<uint8_t>& ropsList,
		GetAttachmentTableRopsListResponse& response);

	// Parse SetColumns response RopsList
	MAPIResult ParseSetColumnsRopsList(const std::vector<uint8_t>& ropsList,
		SetColumnsRopsListResponse& response);

	// Parse QueryRows response RopsList
	MAPIResult ParseQueryRowsRopsList(const std::vector<uint8_t>& ropsList,
		QueryRowsRopsListResponse& response);

	// Parse OpenAttachment response RopsList
	MAPIResult ParseOpenAttachmentRopsList(const std::vector<uint8_t>& ropsList,
		OpenAttachmentRopsListResponse& response);

	// Parse OpenStream response RopsList
	MAPIResult ParseOpenStreamRopsList(const std::vector<uint8_t>& ropsList,
		OpenStreamRopsListResponse& response);

	// Parse ReadStream response RopsList
	MAPIResult ParseReadStreamRopsList(const std::vector<uint8_t>& ropsList,
		ReadStreamRopsListResponse& response);

    // Set client application name
    void SetClientApplication(const std::string& clientApp);

private:
    // Generate GUID for X-ClientInfo and X-RequestId
    std::string GenerateGUID();
    
    // Build request headers
    void BuildHeaders(const std::string& requestType, ::curl_slist** headers);
    
    // Build Connect request body
    std::vector<uint8_t> BuildConnectRequest(const std::string& userDN);

    // Build Execute-type request body (common for Logon, GetPropertiesSpecific, OpenMessage, etc.)
    std::vector<uint8_t> BuildExecuteRequest(const std::vector<uint8_t>& ropBuffer, uint32_t flags = 0x00000003, uint32_t maxRopOut = 0x00008007);

    // Build RopBuffer from payload (RPCHEADEREXT is auto-generated)
    std::vector<uint8_t> BuildRopBuffer(const std::vector<uint8_t>& payload);

    // Build Payload from ropsList and serverObjectHandleTable
    std::vector<uint8_t> BuildPayload(const std::vector<uint8_t>& ropsList,
                                     const std::vector<uint32_t>& serverObjectHandleTable);

    // Build Logon RopsList
    std::vector<uint8_t> BuildLogonRopsList(const std::string& essdn,
                                           uint8_t logonId,
                                           uint8_t outputHandleIndex);

    // Build GetPropertiesSpecific RopsList
    std::vector<uint8_t> BuildGetPropertiesSpecificRopsList(uint8_t logonId,
                                                           uint8_t inputHandleIndex,
                                                           const std::vector<PropertyTag>& propertyTags);

    // Build OpenMessage RopsList
    std::vector<uint8_t> BuildOpenMessageRopsList(uint8_t logonId,
                                                 uint8_t inputHandleIndex,
                                                 uint8_t outputHandleIndex,
                                                 const std::vector<uint8_t>& folderId,
                                                 const std::vector<uint8_t>& messageId);

    // Build GetAttachmentTable RopsList
    std::vector<uint8_t> BuildGetAttachmentTableRopsList(uint8_t logonId,
                                                        uint8_t inputHandleIndex,
                                                        uint8_t outputHandleIndex);

    // Build SetColumns RopsList
    std::vector<uint8_t> BuildSetColumnsRopsList(uint8_t logonId,
                                                uint8_t inputHandleIndex,
                                                const std::vector<PropertyTag>& propertyTags);

    // Build QueryRows RopsList
    std::vector<uint8_t> BuildQueryRowsRopsList(uint8_t logonId,
                                               uint8_t inputHandleIndex);

    // Build OpenAttachment RopsList
    std::vector<uint8_t> BuildOpenAttachmentRopsList(uint8_t logonId,
                                                    uint8_t inputHandleIndex,
                                                    uint8_t outputHandleIndex,
                                                    uint32_t attachmentId);

    // Build OpenStream RopsList
    std::vector<uint8_t> BuildOpenStreamRopsList(uint8_t logonId,
                                                uint8_t inputHandleIndex,
                                                uint8_t outputHandleIndex,
                                                const PropertyTag& propertyTag);

	// Build ReadStream RopsList
	std::vector<uint8_t> BuildReadStreamRopsList(uint8_t logonId, uint8_t inputHandleIndex, uint32_t maximumByteCount);

    // Parse common response part (text lines ending with 0x0D0A, empty line terminates)
    // Returns the offset where the binary body starts
    size_t ParseCommonResponse(const std::vector<uint8_t>& responseData,
                              std::string& commonResponse);

    // Parse Connect response body
    MAPIResult ParseConnectResponse(const std::vector<uint8_t>& responseData,
                                   ConnectResponse& response);

    // Parse Execute-type response common part
    MAPIResult ParseExecuteResponse(const std::vector<uint8_t>& responseData,
                                   ExecuteResponse& response);

    // Parse TypedString from buffer at given offset, returns updated offset
    size_t ParseTypedString(const std::vector<uint8_t>& data, size_t offset,
                           TypedString& typedString);

    // Send HTTP request and get response
    MAPIResult SendRequest(const std::string& requestType,
                          const std::vector<uint8_t>& requestBody,
                          std::vector<uint8_t>& responseBuffer);

private:
    CURL* m_curl;
    std::string m_domain;
    std::string m_username;
    std::string m_password;
    std::string m_serverUrl;
    std::string m_clientGuid;
    std::string m_sessionGuid;
    std::string m_clientApplication;
    uint32_t m_clientInfoCounter;
    uint32_t m_requestIdCounter;
};

} // namespace mapi
