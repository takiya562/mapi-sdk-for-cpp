cmake_minimum_required(VERSION 3.10)
project(mapi-sdk-cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find libcurl
find_package(CURL)

if(NOT CURL_FOUND)
    message(STATUS "CURL not found via find_package, trying manual search...")
    
    # Try to find curl manually in common Windows locations
    find_path(CURL_INCLUDE_DIR curl/curl.h
        PATHS
        "C:/Program Files/curl/include"
        "C:/curl/include"
        "${CMAKE_SOURCE_DIR}/third_party/curl/include"
    )
    
    find_library(CURL_LIBRARY
        NAMES curl libcurl libcurl_imp
        PATHS
        "C:/Program Files/curl/lib"
        "C:/curl/lib"
        "${CMAKE_SOURCE_DIR}/third_party/curl/lib"
    )
    
    if(CURL_INCLUDE_DIR AND CURL_LIBRARY)
        set(CURL_FOUND TRUE)
        set(CURL_INCLUDE_DIRS ${CURL_INCLUDE_DIR})
        set(CURL_LIBRARIES ${CURL_LIBRARY})
        message(STATUS "Found CURL manually: ${CURL_LIBRARY}")
    else()
        message(FATAL_ERROR "CURL not found. Please install libcurl or set CURL_INCLUDE_DIR and CURL_LIBRARY manually.")
    endif()
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CURL_INCLUDE_DIRS})

# Source files
set(SOURCES
    src/mapi_client.cpp
)

# Create library
add_library(mapi-sdk STATIC ${SOURCES})

# Link curl and its dependencies
target_link_libraries(mapi-sdk ${CURL_LIBRARIES})

# Link Windows socket libraries and curl dependencies
if(WIN32)
    target_link_libraries(mapi-sdk 
        ws2_32 
        wldap32 
        crypt32
        bcrypt
        normaliz
    )
    
    # Try to find and link curl's dependencies
    find_library(ZLIB_LIB NAMES z libz PATHS "${CMAKE_SOURCE_DIR}/third_party/curl/lib" "D:/program/curl/lib")
    find_library(SSL_LIB NAMES ssl libssl PATHS "${CMAKE_SOURCE_DIR}/third_party/curl/lib" "D:/program/curl/lib")
    find_library(CRYPTO_LIB NAMES crypto libcrypto PATHS "${CMAKE_SOURCE_DIR}/third_party/curl/lib" "D:/program/curl/lib")
    
    if(ZLIB_LIB)
        target_link_libraries(mapi-sdk ${ZLIB_LIB})
    endif()
    if(SSL_LIB)
        target_link_libraries(mapi-sdk ${SSL_LIB})
    endif()
    if(CRYPTO_LIB)
        target_link_libraries(mapi-sdk ${CRYPTO_LIB})
    endif()
endif()

# Example executable
add_executable(mapi-example examples/connect_example.cpp)
target_link_libraries(mapi-example mapi-sdk)
