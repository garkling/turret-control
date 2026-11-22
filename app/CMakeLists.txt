find_package(Qt6 6.8 REQUIRED COMPONENTS Quick Quick3D)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(turret_app
    main.cpp
)

qt_add_qml_module(turret_app
    URI TurretApp
    VERSION 1.0
    QML_FILES
        Main.qml
)

target_link_libraries(turret_app PRIVATE
    Qt6::Quick
    Qt6::Quick3D
    turret::core
    spdlog::spdlog
)
turret_set_warnings(turret_app)
