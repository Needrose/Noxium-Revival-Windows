cmake_minimum_required(VERSION 3.20)
project(Noxium LANGUAGES CXX OBJC)

file(GLOB_RECURSE sources CONFIGURE_DEPENDS
    "src/*.cpp"
    "src/*.m"
)

add_executable(external main.cpp ${sources})
set_target_properties(external PROPERTIES CXX_STANDARD 20)

target_include_directories(external PRIVATE
    include
    src/update
)

target_compile_options(external PRIVATE
    -O2
    $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wno-comment>
    $<$<COMPILE_LANGUAGE:OBJC>:-Wall;-fobjc-arc>
)

find_library(cocoa Cocoa REQUIRED)
find_library(applicationServices ApplicationServices REQUIRED)
target_link_libraries(external PRIVATE ${cocoa} ${applicationServices})
