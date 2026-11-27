add_executable(turret_tests
    events.hpp
    fake_link.hpp
    limits_tests.cpp
    event_queue_tests.cpp
    positional_mapper_tests.cpp
    motion_profile_tests.cpp
    fire_controller_tests.cpp
    controller_tests.cpp
    control_loop_tests.cpp
    sim_model_tests.cpp
    world_tests.cpp
    session_tests.cpp
    contract/link_contract.hpp
    contract/link_contract.cpp
    contract/sim_contract_tests.cpp
)
target_link_libraries(turret_tests PRIVATE turret::core turret::input turret::transport turret::world turret::session
    GTest::gtest_main)

if(WIN32)
    # raw_mouse.hpp is internal to turret::raw_input
    target_sources(turret_tests PRIVATE
        raw_mouse_tests.cpp
        raw_input_source_tests.cpp
        high_resolution_timer_tests.cpp
    )
    target_include_directories(turret_tests PRIVATE ${PROJECT_SOURCE_DIR}/libs/input/src)
    target_compile_definitions(turret_tests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(turret_tests PRIVATE turret::raw_input turret::platform)
endif()

turret_set_warnings(turret_tests)

include(GoogleTest)
gtest_discover_tests(turret_tests)
