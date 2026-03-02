# MAPI SDK for C++

A lightweight C++ library for downloading email attachments from Exchange servers using the MAPI protocol.

## Features

- Connect to Exchange servers using NTLM authentication
- Download attachments from specified emails
- Simple and efficient API

## Dependencies

- CMake 3.10 or higher
- C++11 compatible compiler (g++ 8.1.0 or clang++ 22.1.0)
- libcurl with SSL support

## Building

```bash
mkdir build
cd build
cmake ..
make
```

## Usage

```cpp
#include "mapi_client.h"

int main() {
    mapi::MAPIClient client;
    
    // Initialize with credentials
    client.Initialize("DOMAIN", "username", "password", 
                     "https://exchange-server.com/mapi/emsmdb");
    
    // Connect to Exchange
    mapi::ConnectResponse response;
    client.Connect("/o=Org/ou=Exchange/cn=Recipients/cn=user", response);
    
    return 0;
}
```

## Current Implementation Status

- [x] Connect interface
- [ ] Logon interface
- [ ] GetPropertiesSpecific interface
- [ ] OpenMessage interface
- [ ] GetAttachmentTable interface
- [ ] Download attachment functionality

## License

MIT License
