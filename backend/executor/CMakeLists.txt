cmake_minimum_required(VERSION 3.20)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
project(executor LANGUAGES C CXX OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(luau
    GIT_REPOSITORY https://github.com/luau-lang/luau.git
    GIT_TAG 2a3d8937c19c8fd9f7b72b6ec9068c62760e6588
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(luau)
set_property(DIRECTORY ${luau_SOURCE_DIR} PROPERTY EXCLUDE_FROM_ALL TRUE)

set(root ${CMAKE_CURRENT_SOURCE_DIR}/..)

set(ZSTD_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ZSTD_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ZSTD_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(ZSTD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(deps/zstd/build/cmake EXCLUDE_FROM_ALL)

set(blake3
    deps/blake3/c/blake3.c
    deps/blake3/c/blake3_dispatch.c
    deps/blake3/c/blake3_portable.c
)
set_source_files_properties(${blake3} PROPERTIES
    COMPILE_DEFINITIONS "BLAKE3_USE_NEON=0;BLAKE3_NO_SSE2;BLAKE3_NO_SSE41;BLAKE3_NO_AVX2;BLAKE3_NO_AVX512"
)

file(GLOB sources CONFIGURE_DEPENDS src/*.cpp src/execution/*.cpp src/network/*.cpp)

find_package(CURL REQUIRED)
add_executable(executor
    main.cpp
    ${sources}
    src/network/bridge.mm
    src/network/websocket.mm
    ${root}/src/memory/memory.cpp
    ${root}/src/memory/instance.cpp
    ${root}/src/gov.cpp
    ${root}/src/roblox/services.cpp
    src/signer/signer.cpp
    src/signer/solver.cpp
    src/signer/bits.cpp
    ${blake3}
)
set_source_files_properties(src/network/websocket.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")
target_include_directories(executor PRIVATE
    src
    ${root}/include
    ${root}/src/update
    deps/blake3/c
    deps/xxhash
    deps/zstd/lib
    ${CURL_INCLUDE_DIRS}
)
target_compile_options(executor PRIVATE -O2 -Wall -Wno-comment)
target_compile_definitions(executor PRIVATE "SCRIPTS=\"${CMAKE_CURRENT_SOURCE_DIR}/scripts\"")
find_library(applicationServices ApplicationServices REQUIRED)
find_library(foundation Foundation REQUIRED)
find_library(appkit AppKit REQUIRED)
target_link_libraries(executor PRIVATE Luau.Compiler Luau.Ast libzstd_static ${applicationServices} ${foundation} ${appkit} CURL::libcurl)

set(entitlements ${CMAKE_CURRENT_SOURCE_DIR}/../../entitlements.plist)
add_custom_command(TARGET executor POST_BUILD
    COMMAND codesign -s - -f --entitlements ${entitlements} $<TARGET_FILE:executor>
)
