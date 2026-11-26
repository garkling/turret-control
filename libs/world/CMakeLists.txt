add_library(turret_world STATIC
    inc/world/geometry.hpp
    src/geometry.cpp
    inc/world/arena.hpp
    src/arena.cpp
    inc/world/shot.hpp
    src/shot.cpp
    inc/world/aim.hpp
    src/aim.cpp
    inc/world/mount.hpp
    src/mount.cpp
)
add_library(turret::world ALIAS turret_world)

target_include_directories(turret_world PUBLIC inc)
target_link_libraries(turret_world PUBLIC turret::contract)
turret_set_warnings(turret_world)
