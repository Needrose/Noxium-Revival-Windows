cmake_minimum_required(VERSION 3.20)
project(external LANGUAGES CXX OBJC OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(root ${CMAKE_CURRENT_SOURCE_DIR}/..)

file(GLOB_RECURSE sources CONFIGURE_DEPENDS
    src/*.cpp
    src/*.m
    src/*.mm
)

add_executable(external
    main.cpp
    ${sources}
    ${root}/src/memory/memory.cpp
    ${root}/src/memory/instance.cpp
    ${root}/src/gov.cpp
    ${root}/src/roblox/services.cpp
)
target_include_directories(external PRIVATE ${root}/include ${root}/src/update)
set_target_properties(external PROPERTIES OSX_ARCHITECTURES "arm64;x86_64")
target_compile_options(external PRIVATE
    -O2
    $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wno-comment>
    $<$<COMPILE_LANGUAGE:OBJC>:-Wall;-fobjc-arc>
    $<$<COMPILE_LANGUAGE:OBJCXX>:-Wall;-fobjc-arc>
)
target_compile_definitions(external PRIVATE "CONFIG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/config.jsonc\"")

find_library(cocoa Cocoa REQUIRED)
find_library(applicationServices ApplicationServices REQUIRED)
target_link_libraries(external PRIVATE ${cocoa} ${applicationServices})

set(entitlements ${CMAKE_CURRENT_SOURCE_DIR}/../../entitlements.plist)
add_custom_command(TARGET external POST_BUILD
    COMMAND codesign -s - -f --entitlements ${entitlements} $<TARGET_FILE:external>
)
