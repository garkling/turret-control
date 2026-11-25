add_library(turret_transport STATIC
    inc/transport/sim_params.hpp
    inc/transport/sim_model.hpp
    src/sim_model.cpp
)
add_library(turret::transport ALIAS turret_transport)

target_include_directories(turret_transport PUBLIC inc)
target_link_libraries(turret_transport PUBLIC turret::contract)
turret_set_warnings(turret_transport)
