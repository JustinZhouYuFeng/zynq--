cmake_minimum_required(VERSION 3.16)

project(hls_digit_recognition LANGUAGES CXX)

add_executable(hls_digit_recognition
    src/main.cpp
)

target_compile_features(hls_digit_recognition PRIVATE cxx_std_17)
target_include_directories(hls_digit_recognition PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

if (MSVC)
    target_compile_options(hls_digit_recognition PRIVATE /W4 /permissive-)
else()
    target_compile_options(hls_digit_recognition PRIVATE -Wall -Wextra -pedantic)
endif()
