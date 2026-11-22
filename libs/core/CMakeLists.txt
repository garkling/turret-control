add_library(turret_core STATIC
    src/limits.cpp
)
add_library(turret::core ALIAS turret_core)

target_include_directories(turret_core PUBLIC inc)
target_link_libraries(turret_core PUBLIC turret::contract)
turret_set_warnings(turret_core)
