add_library(turret_session STATIC
    inc/session/record.hpp
    inc/session/writer.hpp
    src/writer.cpp
    inc/session/reader.hpp
    src/reader.cpp
    inc/session/recording_link.hpp
    src/recording_link.cpp
    inc/session/recording_tap.hpp
    inc/session/session_files.hpp
    inc/session/replay_source.hpp
    src/replay_source.cpp
    src/session_files.cpp
    src/codec.hpp
    src/codec.cpp
    src/text.hpp
)
add_library(turret::session ALIAS turret_session)

target_include_directories(turret_session PUBLIC inc)
target_link_libraries(turret_session
    PUBLIC turret::contract turret::input turret::core
    PRIVATE nlohmann_json::nlohmann_json
)
turret_set_warnings(turret_session)
