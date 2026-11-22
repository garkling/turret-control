add_executable(input_probe
    main.cpp
)
target_compile_definitions(input_probe PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_link_libraries(input_probe PRIVATE spdlog::spdlog user32)
turret_set_warnings(input_probe)
