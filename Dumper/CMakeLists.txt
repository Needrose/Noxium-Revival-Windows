cmake_minimum_required(VERSION 3.20)
project(Dumper LANGUAGES CXX OBJCXX)

set(ARCH "arm64" CACHE STRING "arm64 or x86")

file(GLOB_RECURSE sources CONFIGURE_DEPENDS
    "src/*.cpp"
    "src/*.mm"
)

file(GLOB_RECURSE platform CONFIGURE_DEPENDS
    "${ARCH}/*.cpp"
    "${ARCH}/*.mm"
)

set(cpu "${ARCH}")
if(ARCH STREQUAL "x86")
    set(cpu x86_64)
endif()

add_executable(dumper main.cpp ${sources} ${platform})
set_target_properties(dumper PROPERTIES CXX_STANDARD 20 OSX_ARCHITECTURES ${cpu})

target_include_directories(dumper PRIVATE include)
target_compile_options(dumper PRIVATE -O2 -Wall -Wextra $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
target_compile_definitions(dumper PRIVATE INTRO="${CMAKE_CURRENT_SOURCE_DIR}/intro.txt")

find_library(applicationServices ApplicationServices REQUIRED)
find_library(foundation Foundation REQUIRED)

target_link_libraries(dumper PRIVATE ${applicationServices} ${foundation})
