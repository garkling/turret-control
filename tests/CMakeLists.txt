add_executable(turret_tests
    limits_tests.cpp
)
target_link_libraries(turret_tests PRIVATE turret::core GTest::gtest_main)
turret_set_warnings(turret_tests)

include(GoogleTest)
gtest_discover_tests(turret_tests)
