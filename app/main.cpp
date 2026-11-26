#include "arena_model.hpp"
#include "pipeline.hpp"
#include "turret_view_model.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QVariant>

#include <spdlog/spdlog.h>

#include <cstdlib>
#include <exception>
#include <memory>

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    std::unique_ptr<Pipeline> pipeline;
    try {
        pipeline = std::make_unique<Pipeline>();
    } catch (const std::exception& error) {
        spdlog::critical("startup failed: {}", error.what());
        return EXIT_FAILURE;
    }

    TurretViewModel view_model(pipeline->controller(), pipeline->capabilities());
    ArenaModel arena(pipeline->capabilities().limits);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {"vm", QVariant::fromValue(&view_model)},
        {"arena", QVariant::fromValue(&arena)},
    });
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("TurretApp", "Main");

    auto* window = engine.rootObjects().isEmpty() ? nullptr : qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if (!window) {
        spdlog::critical("the main window wasn't created");
        return EXIT_FAILURE;
    }
    view_model.attach(window);

    return QGuiApplication::exec();
}
