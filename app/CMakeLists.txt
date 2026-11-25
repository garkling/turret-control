find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Quick3D)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(turret_app
    main.cpp
    pipeline.hpp
    pipeline.cpp
    cursor_capture.hpp
    cursor_capture.cpp
)

qt_add_qml_module(turret_app
    URI TurretApp
    VERSION 1.0
    QML_FILES
        Main.qml
        Dial.qml
        SidePanel.qml
    SOURCES
        turret_view_model.hpp
        turret_view_model.cpp
)

target_compile_definitions(turret_app PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(turret_app PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Quick3D
    turret::core
    turret::transport
    turret::raw_input
    turret::platform
    spdlog::spdlog
    user32
)
turret_set_warnings(turret_app)
