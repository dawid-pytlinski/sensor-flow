add_library(sensorflow_gaze
    src/mock_gaze_source.cpp
)

target_include_directories(sensorflow_gaze
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_compile_features(sensorflow_gaze PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(sensorflow_gaze PRIVATE /W4 /permissive-)
else()
    target_compile_options(sensorflow_gaze PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(sensorflow_gaze_diagnostic
    tools/gaze_diagnostic/main.cpp
)

target_link_libraries(sensorflow_gaze_diagnostic PRIVATE sensorflow_gaze)

if(MSVC)
    target_compile_options(sensorflow_gaze_diagnostic PRIVATE /W4 /permissive-)
else()
    target_compile_options(sensorflow_gaze_diagnostic PRIVATE -Wall -Wextra -Wpedantic)
endif()
