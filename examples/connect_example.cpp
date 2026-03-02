#include "mapi_client.h"
#include <iostream>
#include <locale>
#include <codecvt>

int main() {
    mapi::MAPIClient client;
    
    // Initialize with credentials
    mapi::MAPIResult result = client.Initialize(
        "YOURDOMAIN",
        "youruser",
        "password",
        "https://your-exchange-server.com/mapi/emsmdb"
    );
    
    if (result != mapi::MAPIResult::SUCCESS) {
        std::cerr << "Failed to initialize client" << std::endl;
        return 1;
    }
    
    // Set client application name (optional)
    client.SetClientApplication("MyMapiClient/1.0");
    
    // Connect to Exchange
    mapi::ConnectResponse response;
    result = client.Connect("/o=YourOrg/ou=Exchange/cn=Recipients/cn=youruser", response);
    
    if (result != mapi::MAPIResult::SUCCESS) {
        std::cerr << "Connect failed with error: " << static_cast<uint32_t>(result) << std::endl;
        return 1;
    }
    
    // Display response
    std::cout << "Connect successful!" << std::endl;
    std::cout << "Status Code: " << response.statusCode << std::endl;
    std::cout << "Error Code: " << response.errorCode << std::endl;
    std::cout << "Polls Max: " << response.pollsMax << std::endl;
    std::cout << "Retry Count: " << response.retryCount << std::endl;
    std::cout << "Retry Delay: " << response.retryDelay << std::endl;
    std::cout << "DN Prefix: " << response.dnPrefix << std::endl;
    
    // Convert wstring to string for display
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    std::string displayName = converter.to_bytes(response.displayName);
    std::cout << "Display Name: " << displayName << std::endl;
    
    return 0;
}
