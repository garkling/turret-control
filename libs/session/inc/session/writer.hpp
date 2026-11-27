#ifndef TURRET_SESSION_WRITER_HPP
#define TURRET_SESSION_WRITER_HPP

#include <session/record.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>

namespace session {

/**
 * Writes a session file in JSON Lines: a header line, then one Entry per line.
 * Event, Command and State are timed by their own stamp, the rest by the time
 * passed in. Lines are buffered and flushed once a second of session time and
 * on destruction. Not thread-safe: all writes come from one thread
 */
class SessionWriter {
public:
    // throws std::runtime_error if the file can't be created
    SessionWriter(const std::filesystem::path& path, turret::Clock::time_point start);
    ~SessionWriter();

    SessionWriter(const SessionWriter&) = delete;
    SessionWriter& operator=(const SessionWriter&) = delete;

    void write(const input::Event& event);
    void write(const turret::Command& command);
    void write(const turret::State& state);
    void write(turret::Clock::time_point at, const turret::Capabilities& capabilities);
    void write(turret::Clock::time_point at, ActiveRecord active);
    void write(turret::Clock::time_point at, const core::Settings& settings);

    void flush() noexcept;
    [[nodiscard]] bool good() const noexcept {
        return !failed_ && file_.good();
    }

private:
    void append(turret::Clock::time_point at, const Record& record) noexcept;

    // declared before file_, so the stream is gone before its buffer
    std::vector<char> buffer_;
    std::ofstream file_;
    bool failed_ = false;
    turret::Clock::time_point start_;
    std::chrono::microseconds last_flush_{};
};

}

#endif
