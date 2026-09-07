cmake_minimum_required(VERSION 3.20)

set(PROJECT_NAME ATModemSimulator)
project(&{PROJECT_NAME} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(at_modem_server
    src/main.cpp
    src/command_matcher.cpp
    src/serial_server.cpp
    src/config_loader.cpp
)

target_include_directories(at_modem_server PRIVATE src)

configure_file(config.txt config.txt COPYONLY)

add_executable(matcher_tests
    tests/matcher_tests.cpp
    src/command_matcher.cpp
    src/config_loader.cpp
)
target_include_directories(matcher_tests PRIVATE src)