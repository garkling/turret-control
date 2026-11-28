add_library(turret_core STATIC
    inc/core/limits.hpp
    src/limits.cpp
    inc/core/settings.hpp
    inc/core/positional_mapper.hpp
    src/positional_mapper.cpp
    inc/core/motion_profile.hpp
    src/motion_profile.cpp
    inc/core/fire_controller.hpp
    src/fire_controller.cpp
    inc/core/snapshot.hpp
    inc/core/stats.hpp
    inc/core/tap.hpp
    inc/core/controller.hpp
    src/controller.cpp
    inc/core/control_loop.hpp
)
add_library(turret::core ALIAS turret_core)

target_include_directories(turret_core PUBLIC inc)
target_link_libraries(turret_core PUBLIC turret::contract turret::input)
turret_set_warnings(turret_core)
