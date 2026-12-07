cmake_minimum_required(VERSION 3.25)

project(c_http LANGUAGES C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(serverlib
    src/server.c
)

target_include_directories(serverlib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)


add_executable(server
    src/main.c
)

target_link_libraries(server PRIVATE serverlib)