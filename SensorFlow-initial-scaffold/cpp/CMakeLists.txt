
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

# SensorFlow Desktop Application

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(sensorflow_desktop
    desktop/src/main.cpp
)

target_link_libraries(sensorflow_desktop
    PRIVATE
        Qt6::Widgets
        Qt6::Network
)


# SensorFlow icon resources

set_target_properties(sensorflow_desktop PROPERTIES AUTORCC ON)

target_sources(sensorflow_desktop PRIVATE
    desktop/resources/sensorflow.qrc
)

if(WIN32)

    enable_language(RC)

    get_filename_component(
        SENSORFLOW_ICON_FILE
        "${CMAKE_CURRENT_SOURCE_DIR}/../assets/sensorflow_voice.ico"
        ABSOLUTE
    )

    configure_file(
        desktop/resources/sensorflow.rc.in
        "${CMAKE_CURRENT_BINARY_DIR}/sensorflow.rc"
        @ONLY
    )

    target_sources(sensorflow_desktop PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}/sensorflow.rc"
    )

endif()
