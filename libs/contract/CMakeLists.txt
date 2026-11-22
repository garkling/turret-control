add_library(turret_contract INTERFACE)
add_library(turret::contract ALIAS turret_contract)

target_include_directories(turret_contract INTERFACE inc)
target_compile_features(turret_contract INTERFACE cxx_std_20)
