#include "activity_log.hpp"
#include "arena_model.hpp"
#include "logging.hpp"
#include "pipeline.hpp"
#include "turret_view_model.hpp"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QVariant>

#include <spdlog/spdlog.h>

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption log_level(
        QStringLiteral("log-level"),
        QStringLiteral("File log level: trace, debug, info, warn, error, critical, off. The console shows info "
                       "and above, or this level if it is higher."),
        QStringLiteral("level"), QStringLiteral("debug"));
    parser.addOption(log_level);
    parser.process(app);

    const std::string level_name = parser.value(log_level).toStdString();
    const auto level = spdlog::level::from_str(level_name);
    if (level == spdlog::level::off && level_name != "off") {
        spdlog::critical("unknown log level '{}'", level_name);
        return EXIT_FAILURE;
    }

    // the logs folder sits next to the exe, wherever it is started from
    const Logging logging(std::filesystem::path(QCoreApplication::applicationDirPath().toStdWString()), level);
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
    const ActivityLog activity(*pipeline, view_model);
    // shots are traced on the GUI thread, from the state the view model has just taken
    QObject::connect(&view_model, &TurretViewModel::updated, &arena, [&view_model, &arena] {
        if (const auto& state = view_model.snapshot().state) {
            arena.observe(*state);
        }
    });

    return QGuiApplication::exec();
}
