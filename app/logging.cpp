#include "logging.hpp"

#include <QMessageLogContext>
#include <QString>
#include <QtGlobal>

#include <spdlog/formatter.h>
#include <spdlog/pattern_formatter.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr std::size_t file_size = 5 * 1024 * 1024;
// the current file and 4 older ones
constexpr std::size_t old_files = 4;

class AsciiFormatter final : public spdlog::formatter {
public:
    explicit AsciiFormatter(std::string pattern)
    : pattern_(std::move(pattern)), inner_(pattern_) {}

    void format(const spdlog::details::log_msg& msg, spdlog::memory_buf_t& dest) override {
        const std::size_t start = dest.size();
        inner_.format(msg, dest);
        std::size_t out = start;
        for (std::size_t in = start; in < dest.size(); ++in) {
            const auto byte = static_cast<unsigned char>(dest[in]);
            if (byte < 0x80) {
                dest[out++] = dest[in];
            } else if ((byte & 0xC0) != 0x80) {
                dest[out++] = '?';
            }
        }
        dest.resize(out);
    }

    [[nodiscard]] std::unique_ptr<spdlog::formatter> clone() const override {
        return std::make_unique<AsciiFormatter>(pattern_);
    }

private:
    std::string pattern_;
    spdlog::pattern_formatter inner_;
};

spdlog::level::level_enum to_level(const QtMsgType type) noexcept {
    switch (type) {
    case QtDebugMsg: return spdlog::level::debug;
    case QtInfoMsg: return spdlog::level::info;
    case QtWarningMsg: return spdlog::level::warn;
    case QtCriticalMsg: return spdlog::level::err;
    case QtFatalMsg: return spdlog::level::critical;
    }
    return spdlog::level::info;
}

void forward_qt(const QtMsgType type, const QMessageLogContext& context, const QString& message) {
    const std::string text = message.toStdString();
    if (context.category && std::string_view(context.category) != "default") {
        spdlog::log(to_level(type), "qt {}: {}", context.category, text);
    } else {
        spdlog::log(to_level(type), "qt: {}", text);
    }
    if (type == QtFatalMsg) {
        spdlog::default_logger()->flush();
    }
}

}

Logging::Logging(const std::filesystem::path& dir, const spdlog::level::level_enum file_level) {
    const auto console = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    console->set_level(std::max(file_level, spdlog::level::info));
    console->set_formatter(std::make_unique<AsciiFormatter>("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v"));
    std::vector<spdlog::sink_ptr> sinks{console};

    const std::filesystem::path path = (dir / "logs" / "turret.log").make_preferred();
    // path.string() throws on characters outside the ANSI code page, the UTF-8 form never does
    const std::u8string utf8 = path.u8string();
    const std::string shown(utf8.begin(), utf8.end());
    std::string error;
    try {
        std::filesystem::create_directories(path.parent_path());
        auto file = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(path.string(), file_size, old_files);
        file->set_level(file_level);
        file->set_formatter(std::make_unique<AsciiFormatter>("[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] %v"));
        sinks.push_back(std::move(file));
    } catch (const std::exception& e) {
        error = e.what();
    }

    const auto logger = std::make_shared<spdlog::logger>("turret", sinks.begin(), sinks.end());
    logger->set_level(std::min(file_level, spdlog::level::info));
    logger->flush_on(spdlog::level::warn);
    spdlog::set_default_logger(logger);
    spdlog::flush_every(std::chrono::seconds(1));
    qInstallMessageHandler(forward_qt);

    if (!error.empty()) {
        spdlog::error("log file {} wasn't opened, logging to the console only: {}", shown, error);
        return;
    }
    spdlog::info("log file {}", shown);
}

Logging::~Logging() {
    qInstallMessageHandler(nullptr);
    spdlog::shutdown();
    spdlog::set_default_logger(std::make_shared<spdlog::logger>("turret"));
}
