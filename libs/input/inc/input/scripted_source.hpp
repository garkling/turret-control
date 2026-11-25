#ifndef TURRET_INPUT_SCRIPTED_SOURCE_HPP
#define TURRET_INPUT_SCRIPTED_SOURCE_HPP

#include <input/source.hpp>

#include <cstdint>
#include <vector>

namespace input {

/**
 * Source for tests: start() queues a prepared script, push() adds events while
 * the test runs. It has no thread of its own, the caller's thread is the producer
 */
class ScriptedSource final : public IInputSource {
public:
    explicit ScriptedSource(std::vector<Event> script = {});

    void start(EventQueue& out) override;
    void stop() noexcept override;
    [[nodiscard]] std::vector<DeviceInfo> devices() const override;

    // throws std::logic_error if the source isn't started
    void push(Event event);

    [[nodiscard]] std::uint64_t dropped() const noexcept { return dropped_; }

private:
    std::vector<Event> script_;
    EventQueue* queue_ = nullptr;
    std::uint64_t dropped_ = 0;
};

}

#endif
