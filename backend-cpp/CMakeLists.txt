cmake_minimum_required(VERSION 3.16)
project(IronholdBackend VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

include_directories(${CMAKE_SOURCE_DIR}/include)

set(SOURCES
        src/main.cpp
        src/Game.cpp
        src/Entity.cpp
        src/Defenders.cpp
        src/Enemies.cpp
        src/FileManager.cpp
        src/TcpServer.cpp
)

add_executable(ironhold_server ${SOURCES})

target_link_libraries(ironhold_server PRIVATE Threads::Threads)

if(WIN32)
    target_link_libraries(ironhold_server PRIVATE ws2_32)
endif()