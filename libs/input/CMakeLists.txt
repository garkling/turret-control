add_library(turret_input STATIC
    inc/input/event.hpp
    inc/input/source.hpp
    inc/input/scripted_source.hpp
    src/scripted_source.cpp
)
add_library(turret::input ALIAS turret_input)

target_include_directories(turret_input PUBLIC inc)
target_compile_features(turret_input PUBLIC cxx_std_20)
target_link_libraries(turret_input PUBLIC SPSCQueue::SPSCQueue)
turret_set_warnings(turret_input)

if(WIN32)
    add_library(turret_raw_input STATIC
        inc/input/raw_input_source.hpp
        src/raw_input_source.cpp
        src/raw_mouse.hpp
        src/raw_mouse.cpp
        src/win32_handles.hpp
        src/win32_handles.cpp
    )
    add_library(turret::raw_input ALIAS turret_raw_input)

    target_include_directories(turret_raw_input PRIVATE src)
    target_compile_definitions(turret_raw_input PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    target_link_libraries(turret_raw_input
        PUBLIC turret::input
        PRIVATE spdlog::spdlog user32
    )
    turret_set_warnings(turret_raw_input)
endif()
