cmake_minimum_required(VERSION 3.12)
project(movie_booking LANGUAGES CXX)

option(MB_BUILD_TESTS "Build unit tests" ON)
option(MB_BUILD_CLI   "Build CLI demo app" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(booking STATIC
    src/BookingService.cpp
)

target_include_directories(booking
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

if (MSVC)
    target_compile_options(booking PRIVATE /W4 /permissive-)
else()
    target_compile_options(booking PRIVATE -Wall -Wextra -Wpedantic)
endif()

if (MB_BUILD_CLI)
    add_executable(booking_cli app/main.cpp)
    target_link_libraries(booking_cli PRIVATE booking)
endif()

if (MB_BUILD_TESTS)
    add_executable(booking_tests tests/test_booking.cpp)
    target_link_libraries(booking_tests PRIVATE booking)
endif()
