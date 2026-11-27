#ifndef TURRET_APP_LOGGING_HPP
#define TURRET_APP_LOGGING_HPP

#include <spdlog/common.h>

#include <filesystem>

/**
 * The default spdlog logger writes to the console and to logs/turret.log in dir.
 * Qt's own messages, QML errors among them, go to the same logger.
 */
void setup_logging(const std::filesystem::path& dir, spdlog::level::level_enum file_level);

#endif
