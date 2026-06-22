cmake_minimum_required(VERSION 3.16)

project(source-rcon
        VERSION 0.1.0
        DESCRIPTION "Source RCON protocol client library and CLI"
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# --- Library ---------------------------------------------------------------
add_library(srcon STATIC
    src/rcon.cpp
    src/packet.cpp
    src/tcp_socket.cpp)

target_include_directories(srcon PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

if(MSVC)
    target_compile_options(srcon PRIVATE /W4)
else()
    target_compile_options(srcon PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_link_libraries(srcon PUBLIC ws2_32)
endif()

# --- CLI example -----------------------------------------------------------
add_executable(srcon-cli examples/rcon_cli.cpp)
target_link_libraries(srcon-cli PRIVATE srcon)

# --- Tests -----------------------------------------------------------------
enable_testing()
add_executable(srcon-tests tests/test_packet.cpp)
target_link_libraries(srcon-tests PRIVATE srcon)
add_test(NAME packet_codec COMMAND srcon-tests)
