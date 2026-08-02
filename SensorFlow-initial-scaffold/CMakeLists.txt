cmake_minimum_required(VERSION 3.24)

project(
    SensorFlow
    VERSION 0.1.0
    DESCRIPTION "Accessible Windows interaction using eye tracking, voice control, and sensor input."
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep executable paths predictable for single- and multi-config generators.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config} "${CMAKE_BINARY_DIR}/bin")
endforeach()

option(SENSORFLOW_BUILD_TESTS "Build SensorFlow tests" ON)

add_subdirectory(cpp)

if(SENSORFLOW_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests/cpp)
endif()
