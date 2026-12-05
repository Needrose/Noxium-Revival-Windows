cmake_minimum_required(VERSION 3.16)

project(RbxDumperV2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_VS_PLATFORM_NAME)
    set(CMAKE_VS_PLATFORM_NAME "x64")
endif()

if(NOT CMAKE_VS_PLATFORM_NAME STREQUAL "x64" AND
        NOT CMAKE_VS_PLATFORM_NAME STREQUAL "x86")
    message(FATAL_ERROR "${CMAKE_VS_PLATFORM_NAME} architecture is not supported!")
endif()

set(CMAKE_CONFIGURATION_TYPES Debug Release CACHE STRING "" FORCE)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(FetchContent)
FetchContent_Declare(
        Zydis
        GIT_REPOSITORY https://github.com/zyantific/zydis.git
        GIT_TAG v4.1.1
        GIT_SHALLOW TRUE
)
set(ZYDIS_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(ZYDIS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZYDIS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(Zydis)

set(PROJECT_NAME dumper)

set(Header_Files
        classes/helper.h
        classes/offset.h
        classes/roblox.h
        classes/vectors.h
        dump/dump.h
        globals.h
        lib/dissasemble.h
        lib/mem.hpp
        lib/json.hpp
        lib/logger.h
        lib/patternScanning.hpp
        lib/rtti.hpp
)

set(Source_Files
        classes/helper.cpp
        classes/offset.cpp
        classes/roblox.cpp
        dump/animation.cpp
        dump/camera.cpp
        dump/dataModel.cpp
        dump/fflags.cpp
        dump/general.cpp
        dump/interactables.cpp
        dump/lighting.cpp
        dump/mouse.cpp
        dump/parts.cpp
        dump/players.cpp
        dump/scripts.cpp
        dump/pointerDump.cpp
        dump/ui.cpp
        dump/workspace.cpp
        lib/rtti.cpp
        main.cpp
        dump/meshContentProvider.cpp
)

add_executable(${PROJECT_NAME}
        ${Header_Files}
        ${Source_Files}
)

set_target_properties(${PROJECT_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}"
)

target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/lib
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
        ZYDIS_STATIC_BUILD
        _CRT_SECURE_NO_WARNINGS
        _CONSOLE
        OFFSETS="${CMAKE_CURRENT_SOURCE_DIR}/../backend/src/update"
        BUILD="${CMAKE_BINARY_DIR}"
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
            /permissive-
            /sdl
            /W3
    )

    target_link_options(${PROJECT_NAME} PRIVATE
            /DEBUG
            /SUBSYSTEM:CONSOLE
    )

    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        target_compile_options(${PROJECT_NAME} PRIVATE
                /Oi
                /Gy
        )

        target_link_options(${PROJECT_NAME} PRIVATE
                /OPT:REF
                /OPT:ICF
        )
    endif()
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
        Zydis
)
