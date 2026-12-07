cmake_minimum_required(VERSION 3.25)

project(c_http LANGUAGES C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(serverlib
    src/server.c
    src/http.c
    src/client.c
)

target_include_directories(serverlib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)


add_executable(server
    src/main.c
)

target_link_libraries(server PRIVATE serverlib)


include(CTest)

if(BUILD_TESTING)
    # Compile the test executable
    add_executable(test_http tests/http_tests.c)
    target_link_libraries(test_http PRIVATE serverlib)

    # Register the executable with CTest
    add_test(NAME HTTP_parsing_test COMMAND test_http)
endif()