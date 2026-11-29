cmake_minimum_required(VERSION 3.16)

project(custom_http_server
    VERSION 0.1.0
    DESCRIPTION "A lightweight HTTP/1.1 server built with C++17 and POSIX sockets"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
)

add_executable(custom_http_server
    src/net/TcpSocket.cpp
    src/net/TcpListener.cpp
    src/main.cpp
)

target_include_directories(custom_http_server
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

enable_testing()

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(
        NAME tcp_echo_connections_and_shutdown
        COMMAND
            ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/test_tcp_server.py
            $<TARGET_FILE:custom_http_server>
    )
endif()
