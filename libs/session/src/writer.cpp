#include <session/writer.hpp>

#include "codec.hpp"
#include "text.hpp"

#include <format>
#include <stdexcept>

namespace session {

namespace {

constexpr std::chrono::seconds flush_period{1};
// a second of input from an 8000 Hz mouse is about 500 KB
constexpr std::size_t buffer_size = 1024 * 1024;

std::string utc_now() {
    return std::format("{:%Y-%m-%dT%H:%M:%SZ}", std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()));
}

void put_line(std::ofstream& file, const Json& json) {
    // a string that isn't valid UTF-8 (a fault text from a device) is written with replacement characters, not thrown
    file << json.dump(-1, ' ', false, Json::error_handler_t::replace) << '\n';
}

}

SessionWriter::SessionWriter(const std::filesystem::path& path, const turret::Clock::time_point start)
    : buffer_(buffer_size), start_(start) {
    // the buffer has to be set before the file is opened
    file_.rdbuf()->pubsetbuf(buffer_.data(), static_cast<std::streamsize>(buffer_.size()));
    file_.open(path, std::ios::binary | std::ios::trunc);
    if (!file_) {
        throw std::runtime_error("can't create session file " + utf8(path));
    }
    put_line(file_, Json{{"type", "session"}, {"version", format_version}, {"started", utc_now()}});
}

SessionWriter::~SessionWriter() {
    flush();
}

template <typename T>
void SessionWriter::append(const turret::Clock::time_point at, const T& record) noexcept {
    if (failed_) {
        return;
    }
    try {
        const auto t = std::chrono::duration_cast<std::chrono::microseconds>(at - start_);
        put_line(file_, encode(Entry{t, record}));
        if (!file_) {
            failed_ = true;
            return;
        }
        if (t - last_flush_ >= flush_period) {
            flush();
            last_flush_ = t;
        }
    } catch (...) {
        // out of memory or a value the codec can't name: the recording stops, the control tick goes on
        failed_ = true;
    }
}

void SessionWriter::write(const input::Event& event) noexcept {
    append(event.stamp, event);
}

void SessionWriter::write(const turret::Command& command) noexcept {
    append(command.stamp, command);
}

void SessionWriter::write(const turret::State& state) noexcept {
    append(state.stamp, state);
}

void SessionWriter::write(const turret::Clock::time_point at, const turret::Capabilities& capabilities) noexcept {
    append(at, capabilities);
}

void SessionWriter::write(const turret::Clock::time_point at, const ActiveRecord active) noexcept {
    append(at, active);
}

void SessionWriter::write(const turret::Clock::time_point at, const core::Settings& settings) noexcept {
    append(at, settings);
}

void SessionWriter::flush() noexcept {
    try {
        file_.flush();
    } catch (...) {
        failed_ = true;
    }
    if (!file_) {
        failed_ = true;
    }
}

}
