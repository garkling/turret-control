#include <session/replay_source.hpp>

#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace session {

namespace {

// how long one wait may last, so stop() doesn't sit through a long pause in the recording
constexpr std::chrono::milliseconds wait_slice{50};

bool replayed(const Record& record) noexcept {
    return std::holds_alternative<input::Event>(record) || std::holds_alternative<ActiveRecord>(record) ||
           std::holds_alternative<core::Settings>(record);
}

}

ReplaySource::ReplaySource(const Session& session, core::Controller& controller, Waiter wait)
    : controller_(controller), wait_(std::move(wait)) {
    for (const Entry& entry : session.entries) {
        if (replayed(entry.record)) {
            entries_.push_back(entry);
        }
    }
    // events are recorded by their own stamps, so the file isn't strictly in time order
    std::stable_sort(
        entries_.begin(),
        entries_.end(),
        [](const Entry& a, const Entry& b) { return a.t < b.t; }
    );
    if (!entries_.empty()) {
        start_offset_ = entries_.front().t;
        duration_ = entries_.back().t - start_offset_;
    }
}

ReplaySource::~ReplaySource() {
    stop();
}

void ReplaySource::start(input::EventQueue& out) {
    if (thread_.joinable()) {
        throw std::logic_error("ReplaySource is already started");
    }
    thread_ = std::jthread([this, &out](const std::stop_token& stop) { run(stop, out); });
}

void ReplaySource::stop() noexcept {
    if (thread_.joinable()) {
        thread_.request_stop();
        thread_.join();
    }
}

std::vector<input::DeviceInfo> ReplaySource::devices() const {
    return {{0, "replay"}};
}

bool ReplaySource::wait_until(const std::stop_token& stop, const turret::Clock::time_point deadline) const {
    while (!stop.stop_requested()) {
        const auto now = turret::Clock::now();
        if (now >= deadline) {
            return true;
        }
        wait_(std::min(deadline, now + wait_slice));
    }
    return false;
}

void ReplaySource::run(const std::stop_token& stop, input::EventQueue& out) {
    const auto origin = turret::Clock::now();
    std::uint64_t dropped = 0;
    for (const Entry& entry : entries_) {
        const auto offset = entry.t - start_offset_;
        if (!wait_until(stop, origin + std::chrono::duration_cast<turret::Clock::duration>(offset))) {
            return;
        }
        std::visit(
            [&](const auto& record) {
                using T = std::decay_t<decltype(record)>;
                if constexpr (std::is_same_v<T, input::Event>) {
                    input::Event event = record;
                    event.stamp = turret::Clock::now();
                    input::push_or_drop(out, std::move(event), dropped);
                    dropped_.store(dropped, std::memory_order_relaxed);
                } else if constexpr (std::is_same_v<T, ActiveRecord>) {
                    controller_.set_active(record.on);
                } else if constexpr (std::is_same_v<T, core::Settings>) {
                    controller_.set_settings(record);
                }
            },
            entry.record);
        position_.store(offset.count(), std::memory_order_relaxed);
    }
    controller_.set_active(false);
    finished_.store(true, std::memory_order_relaxed);
}

}
