#ifndef TURRET_APP_LOGGING_HPP
#define TURRET_APP_LOGGING_HPP

#include <spdlog/common.h>

#include <filesystem>
#include <string>

// path.string() throws on characters outside the ANSI code page, the UTF-8 form never does
[[nodiscard]] std::string to_utf8(const std::filesystem::path& path);

/**
 * While it lives, the default spdlog logger writes to the console and to
 * logs/turret.log in dir, and Qt's own messages, QML errors among them, go to
 * the same logger. The destructor gives Qt its own handler back and stops spdlog
 */
class Logging {
public:
    Logging(const std::filesystem::path& dir, spdlog::level::level_enum file_level);
    ~Logging();

    Logging(const Logging&) = delete;
    Logging& operator=(const Logging&) = delete;
};

#endif
