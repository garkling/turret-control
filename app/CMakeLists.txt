find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Quick3D)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(turret_app
    main.cpp
    pipeline.hpp
    pipeline.cpp
    cursor_capture.hpp
    cursor_capture.cpp
    logging.hpp
    logging.cpp
    activity_log.hpp
    activity_log.cpp
)

qt_add_qml_module(turret_app
    URI TurretApp
    VERSION 1.0
    QML_FILES
        Main.qml
        Scene.qml
        BarrelView.qml
        Crosshair.qml
        Badge.qml
        SidePanel.qml
        Turret.qml
        assets/s1/chassis/S1Chassis.qml
        assets/s1/yaw/S1Yaw.qml
        assets/s1/pitch/S1Pitch.qml
    RESOURCES
        assets/s1/chassis/meshes/s1Chassis_mesh.mesh
        assets/s1/chassis/maps/textureData.png
        assets/s1/chassis/maps/textureData8.png
        assets/s1/chassis/maps/textureData11.png
        assets/s1/chassis/maps/textureData14.png
        assets/s1/yaw/meshes/s1Yaw_mesh.mesh
        assets/s1/yaw/maps/textureData.png
        assets/s1/pitch/meshes/s1Pitch_mesh.mesh
        assets/s1/pitch/maps/textureData.png
        assets/s1/pitch/maps/textureData9.png
    SOURCES
        turret_view_model.hpp
        turret_view_model.cpp
        arena_model.hpp
        arena_model.cpp
)

target_compile_definitions(turret_app PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(turret_app PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Quick3D
    turret::core
    turret::transport
    turret::world
    turret::session
    turret::raw_input
    turret::platform
    spdlog::spdlog
    user32
)
turret_set_warnings(turret_app)
if(MSVC)
    # C++ that qmlcachegen generates from QML bindings trips C4702 inside Qt headers
    target_compile_options(turret_app PRIVATE /wd4702)
endif()
