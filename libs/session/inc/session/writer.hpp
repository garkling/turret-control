#ifndef TURRET_SESSION_WRITER_HPP
#define TURRET_SESSION_WRITER_HPP

#include <session/record.hpp>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>

namespace session {

/**
 * Writes a session file in JSON Lines: a header line, then one Entry per line.
 * Event, Command and State are timed by their own stamp, the rest by the time
 * passed in. Lines are buffered and flushed once a second of session time and
 * on destruction. Not thread-safe: all writes come from one thread;
 * good() may be called from any thread. Writes never throw.
 */
class SessionWriter {
public:
    // throws std::runtime_error if the file can't be created
    SessionWriter(const std::filesystem::path& path, turret::Clock::time_point start);
    ~SessionWriter();

    SessionWriter(const SessionWriter&) = delete;
    SessionWriter& operator=(const SessionWriter&) = delete;

    void write(const input::Event& event) noexcept;
    void write(const turret::Command& command) noexcept;
    void write(const turret::State& state) noexcept;
    void write(turret::Clock::time_point at, const turret::Capabilities& capabilities) noexcept;
    void write(turret::Clock::time_point at, ActiveRecord active) noexcept;
    void write(turret::Clock::time_point at, const core::Settings& settings) noexcept;

    void flush() noexcept;
    // the time the session counts from
    [[nodiscard]] turret::Clock::time_point start() const noexcept { return start_; }
    [[nodiscard]] bool good() const noexcept {
        return !failed_.load(std::memory_order_relaxed);
    }

private:
    // the record is copied into an Entry inside, where a failure is caught
    template <typename T>
    void append(turret::Clock::time_point at, const T& record) noexcept;

    // declared before file_, so the stream is gone before its buffer
    std::vector<char> buffer_;
    std::ofstream file_;
    std::atomic<bool> failed_{false};
    turret::Clock::time_point start_;
    std::chrono::microseconds last_flush_{};
};

}

#endif
