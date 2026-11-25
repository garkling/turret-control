add_library(turret_platform STATIC
    inc/platform/high_resolution_timer.hpp
    src/high_resolution_timer.cpp
)
add_library(turret::platform ALIAS turret_platform)

target_include_directories(turret_platform PUBLIC inc)
target_compile_features(turret_platform PUBLIC cxx_std_20)
target_compile_definitions(turret_platform PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
turret_set_warnings(turret_platform)
