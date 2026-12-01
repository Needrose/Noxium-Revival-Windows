cmake_minimum_required(VERSION 3.20)
project(Noxium LANGUAGES C CXX ASM_MASM)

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

find_package(CURL REQUIRED)

file(GLOB_RECURSE execution CONFIGURE_DEPENDS src/exps/executor/src/*.cpp)
add_library(execution STATIC ${execution} ${blake3})
target_include_directories(execution PRIVATE
    src/exps/executor/src include src src/update
    deps/blake3/c deps/xxhash deps/zstd/lib
)
if(MSVC)
    target_compile_options(execution PRIVATE /O2 /W3 /EHsc /utf-8)
else()
    target_compile_options(execution PRIVATE -O2 -Wall -Wno-comment)
endif()
target_compile_definitions(execution PRIVATE NMC "SCRIPTS=\"${CMAKE_CURRENT_SOURCE_DIR}/src/exps/executor/scripts\"")
target_link_libraries(execution PUBLIC Luau.Compiler Luau.Ast libzstd_static CURL::libcurl)

file(GLOB_RECURSE sources CONFIGURE_DEPENDS src/exps/external/src/*.cpp src/api/*.cpp)
add_executable(backend
    main.cpp
    ${sources}
    src/config.cpp
    src/memory/luck.asm
    src/memory/memory.cpp
    src/memory/hooks.cpp
    src/memory/instance.cpp
    src/roblox/game.cpp
    src/roblox/services.cpp
)
target_include_directories(backend PRIVATE src/exps/external/src src include src/update deps/httplib)
if(MSVC)
    target_compile_options(backend PRIVATE /O2 /W3 /EHsc /utf-8)
else()
    target_compile_options(backend PRIVATE -O2 -Wall -Wno-comment)
endif()
target_compile_definitions(backend PRIVATE NMC "CONFIG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/config.jsonc\"" "FONTS=\"${CMAKE_CURRENT_SOURCE_DIR}/../frontend/src/assets/fonts\"")
target_link_libraries(backend PRIVATE execution ws2_32)
