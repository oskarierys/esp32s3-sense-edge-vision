cmake_minimum_required(VERSION 3.16)
project(edge_vision_host_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

add_executable(test_edge_vision
    test_edge_vision.cpp
    ../main/src/overlay_renderer.cpp
    ../main/src/frame_protocol.cpp
)

target_include_directories(test_edge_vision PRIVATE
    ../main/include
)

add_test(NAME EdgeVisionUnitTests COMMAND test_edge_vision)