add_executable(sensorflow_gaze_tests
    test_mock_gaze_source.cpp
)

target_link_libraries(sensorflow_gaze_tests PRIVATE sensorflow_gaze)

add_test(NAME sensorflow_gaze_tests COMMAND sensorflow_gaze_tests)
