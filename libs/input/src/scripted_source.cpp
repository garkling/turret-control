#include <input/scripted_source.hpp>

#include <stdexcept>
#include <utility>

namespace input {

ScriptedSource::ScriptedSource(std::vector<Event> script) : script_(std::move(script)) {}

void ScriptedSource::start(EventQueue& out) {
    if (queue_ != nullptr) {
        throw std::logic_error("ScriptedSource is already running");
    }
    queue_ = &out;
    for (const auto& event : script_) {
        push_or_drop(*queue_, event, dropped_);
    }
}

void ScriptedSource::stop() noexcept {
    queue_ = nullptr;
}

std::vector<DeviceInfo> ScriptedSource::devices() const {
    return {};
}

void ScriptedSource::push(Event event) {
    if (queue_ == nullptr) {
        throw std::logic_error("ScriptedSource is not running");
    }
    push_or_drop(*queue_, std::move(event), dropped_);
}

}
