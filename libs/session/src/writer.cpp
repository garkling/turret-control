#include <session/writer.hpp>

#include "codec.hpp"

#include <format>
#include <stdexcept>

namespace session {

namespace {

constexpr std::chrono::seconds flush_period{1};

std::string utc_now() {
    return std::format("{:%Y-%m-%dT%H:%M:%SZ}", std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()));
}

void put_line(std::ofstream& file, const Json& json) {
    // a string that isn't valid UTF-8 (a fault text from a device) is written with replacement characters, not thrown
    file << json.dump(-1, ' ', false, Json::error_handler_t::replace) << '\n';
}

}

SessionWriter::SessionWriter(const std::filesystem::path& path, const turret::Clock::time_point start)
    : file_(path, std::ios::binary | std::ios::trunc), start_(start) {
    if (!file_) {
        throw std::runtime_error("can't create session file " + path.string());
    }
    put_line(file_, Json{{"type", "session"}, {"version", format_version}, {"started", utc_now()}});
}

SessionWriter::~SessionWriter() {
    flush();
}

void SessionWriter::write(const input::Event& event) {
    append(event.stamp, event);
}

void SessionWriter::write(const turret::Command& command) {
    append(command.stamp, command);
}

void SessionWriter::write(const turret::State& state) {
    append(state.stamp, state);
}

void SessionWriter::write(const turret::Clock::time_point at, const turret::Capabilities& capabilities) {
    append(at, capabilities);
}

void SessionWriter::write(const turret::Clock::time_point at, const ActiveRecord active) {
    append(at, active);
}

void SessionWriter::write(const turret::Clock::time_point at, const core::Settings& settings) {
    append(at, settings);
}

void SessionWriter::flush() {
    file_.flush();
}

void SessionWriter::append(const turret::Clock::time_point at, const Record& record) {
    const auto t = std::chrono::duration_cast<std::chrono::microseconds>(at - start_);
    put_line(file_, encode(Entry{t, record}));
    if (t - last_flush_ >= flush_period) {
        flush();
        last_flush_ = t;
    }
}

}
