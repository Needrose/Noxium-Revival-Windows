cmake_minimum_required(VERSION 3.20)
project(Noxium LANGUAGES C CXX ASM_MASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

FetchContent_Declare(httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.20.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(httplib)
option(ENABLE_EXECUTOR "Build external executor" OFF)

if(ENABLE_EXECUTOR)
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
endif()

add_executable(backend
    main.cpp
    src/api/api.cpp
    src/api/http.cpp
    src/config.cpp
    src/random.cpp
    src/memory/luck.asm
    src/memory/memory.cpp
    src/memory/instance.cpp
    src/network/http.cpp
    src/roblox/game.cpp
    src/roblox/services.cpp
    src/exps/external/src/features/api/game.cpp
    src/exps/external/src/features/api/instances.cpp
    src/exps/external/src/features/api/players.cpp
    src/exps/external/src/features/api/players/headshots.cpp
    src/exps/external/src/features/api/universal/tptoplayer/tptoplayer.cpp
    src/exps/external/src/features/games/flingthingsandpeople/features/aimbot/silentgrab.cpp
    src/exps/external/src/features/games/flingthingsandpeople/game.cpp
    src/exps/external/src/features/universal/aimbot/aimbot.cpp
    src/exps/external/src/features/universal/aimbot/options/modes/camera_mode.cpp
    src/exps/external/src/features/universal/aimbot/options/modes/mouse_mode.cpp
    src/exps/external/src/features/universal/aimbot/run.cpp
    src/exps/external/src/features/universal/aimbot/silent/silent.cpp
    src/exps/external/src/features/universal/checks/friendcheck.cpp
    src/exps/external/src/features/universal/checks/healthcheck.cpp
    src/exps/external/src/features/universal/checks/teamcheck.cpp
    src/exps/external/src/features/universal/checks/wallcheck.cpp
    src/exps/external/src/features/universal/checks/whitelist.cpp
    src/exps/external/src/features/universal/clicktp/clicktp.cpp
    src/exps/external/src/features/universal/esp/esp.cpp
    src/exps/external/src/features/universal/esp/options/stabilizer.cpp
    src/exps/external/src/features/universal/features.cpp
    src/exps/external/src/features/universal/fly/fly.cpp
    src/exps/external/src/features/universal/fly/run.cpp
    src/exps/external/src/features/universal/fov/fov.cpp
    src/exps/external/src/features/universal/freecam/freecam.cpp
    src/exps/external/src/features/universal/freecam/run.cpp
    src/exps/external/src/features/universal/fullbright/fullbright.cpp
    src/exps/external/src/features/universal/hitboxexpander/hitboxexpander.cpp
    src/exps/external/src/features/universal/humanoid/humanoid.cpp
    src/exps/external/src/features/universal/humanoid/properties/jumpheight.cpp
    src/exps/external/src/features/universal/humanoid/properties/jumppower.cpp
    src/exps/external/src/features/universal/humanoid/properties/usejumppower.cpp
    src/exps/external/src/features/universal/humanoid/properties/walkspeed.cpp
    src/exps/external/src/features/universal/infjump/infjump.cpp
    src/exps/external/src/features/universal/noclip/noclip.cpp
    src/exps/external/src/features/universal/nofog/nofog.cpp
    src/exps/external/src/features/universal/spectate/spectate.cpp
    src/exps/external/src/features/universal/tptoplayer/tptoplayer.cpp
    src/exps/external/src/features/universal/triggerbot/options/randomized_delay.cpp
    src/exps/external/src/features/universal/triggerbot/options/randomized_reaction_time.cpp
    src/exps/external/src/features/universal/triggerbot/run.cpp
    src/exps/external/src/features/universal/triggerbot/triggerbot.cpp
    src/exps/external/src/features/universal/unlockedcamerazoom/unlockedcamerazoom.cpp
    src/exps/external/src/features/universal/velocityspeed/velocityspeed.cpp
    src/exps/external/src/features/universal/workspace/properties/gravity.cpp
    src/exps/external/src/features/universal/workspace/workspace.cpp
    src/exps/external/src/other/input.cpp
    src/exps/external/src/roblox/basepart.cpp
    src/exps/external/src/roblox/camera.cpp
    src/exps/external/src/roblox/datamodel.cpp
    src/exps/external/src/roblox/humanoids.cpp
    src/exps/external/src/roblox/localplayer.cpp
    src/exps/external/src/roblox/rig.cpp
    src/exps/external/src/roblox/teams.cpp
    src/exps/external/src/roblox/visualengine.cpp
)
target_include_directories(backend PRIVATE src/exps/external/src src include src/update deps/httplib)
if(MSVC)
    target_compile_options(backend PRIVATE /O2 /W3 /EHsc /utf-8)
else()
    target_compile_options(backend PRIVATE -O2 -Wall -Wno-comment)
endif()
target_compile_definitions(backend PRIVATE NMC NOMINMAX WIN32_LEAN_AND_MEAN "CONFIG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/config.jsonc\"" "FONTS=\"${CMAKE_CURRENT_SOURCE_DIR}/../frontend/src/assets/fonts\"")
target_link_libraries(backend PRIVATE ws2_32 shell32 ole32 winmm nlohmann_json::nlohmann_json httplib::httplib)
if(ENABLE_EXECUTOR)
    target_link_libraries(backend PRIVATE execution)
    target_compile_definitions(backend PRIVATE HAS_EXECUTOR)
endif()
