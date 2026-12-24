# SPDX-License-Identifier: MPL-2.0
cmake_minimum_required(VERSION 3.20)

project(
    LyntraNet
    VERSION 0.5.5
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(LyntraNet_VERSION_TAG "dev")
string(TIMESTAMP BUILD_DATE "%Y-%m-%d %H:%M:%S")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/LT/Core/Version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/LT/Version.h"
    @ONLY
)

# Select only the platform sources with an implemented backend.
if(WIN32)
    set(LYNTRANET_PLATFORM Windows)
    set(LYNTRANET_BRIDGE_SOURCE src/Platform/Windows/Protocol/Packet/CallBackBridge.cpp)
    set(LYNTRANET_PLATFORM_SOURCES
        src/Platform/Windows/Backend/IOCP/IOCompletionPort.cpp
        src/Platform/Windows/Backend/IOCP/LyntraIOCPCore.cpp
        src/Platform/Windows/Core/LyntraServer.cpp
        src/Platform/Windows/Network/ClientManager.cpp
        src/Platform/Windows/Network/IPAddress.cpp
        src/Platform/Windows/Network/IPEndPoint.cpp
        src/Platform/Windows/Network/NetworkClient.cpp
        src/Platform/Windows/Network/NetworkSocket.cpp
        src/Platform/Windows/Network/Session.cpp
        ${LYNTRANET_BRIDGE_SOURCE}
    )
else()
    message(FATAL_ERROR "LyntraNet has no backend for ${CMAKE_SYSTEM_NAME} yet. Only Windows IOCP is implemented.")
endif()

# Discover headers for IDE browsing. Compilation units are listed explicitly.
set(LYNTRANET_HEADERS include/LT/LyntraNet.h)
foreach(module IN ITEMS Backend Concurrency Core Memory Network Protocol Security Transport Platform/${LYNTRANET_PLATFORM})
    file(GLOB_RECURSE module_headers CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/include/LT/${module}/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/include/LT/${module}/*.inl"
    )
    list(APPEND LYNTRANET_HEADERS ${module_headers})
endforeach()

set(LYNTRANET_SOURCES
    src/Memory/x86/Memory.cpp
    src/Protocol/Packet/Packet.cpp
    ${LYNTRANET_PLATFORM_SOURCES}
    ${LYNTRANET_HEADERS}
)

add_library(LyntraNet STATIC
    ${LYNTRANET_SOURCES}
    ThirdParty/Protobuf/Generated/Packet.pb.cc
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${LYNTRANET_SOURCES})

target_include_directories(LyntraNet
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/Protobuf/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/Protobuf/Generated"
)
target_compile_features(LyntraNet PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(LyntraNet PRIVATE
        /permissive-
        /W4
        /MP
        /utf-8
        /Zc:__cplusplus
        /Zc:preprocessor
    )
    target_compile_definitions(LyntraNet PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
else()
    target_compile_options(LyntraNet PRIVATE -Wall -Wextra -Wpedantic)
endif()

set(protobuf_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(protobuf_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(protobuf_BUILD_PROTOC_BINARIES OFF CACHE BOOL "" FORCE)
add_subdirectory(ThirdParty/Protobuf/cmake)
target_link_libraries(LyntraNet PRIVATE libprotobuf)

if(WIN32)
    # The static library and DLL both compile CallBackBridge.cpp.
    target_compile_definitions(LyntraNet PRIVATE LT_BRIDGE_STATIC)
    target_precompile_headers(LyntraNet PRIVATE src/Platform/Windows/pch.h)
    target_link_libraries(LyntraNet PRIVATE ws2_32 mswsock)

    add_library(LyntraNetBridge SHARED ${LYNTRANET_BRIDGE_SOURCE})
    target_include_directories(LyntraNetBridge PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(LyntraNetBridge PRIVATE LT_EXPORTS)
endif()

enable_testing()
if(WIN32)
    add_subdirectory(tests/Windows tests)
endif()
