#ifndef TURRET_INPUT_SOURCE_HPP
#define TURRET_INPUT_SOURCE_HPP

#include <input/event.hpp>

#include <rigtorp/SPSCQueue.h>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace input {

using EventQueue = rigtorp::SPSCQueue<Event>;

inline constexpr std::size_t default_queue_capacity = 4096;

class InputError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * Producer of input events. start() delivers events into the queue from the
 * source's own thread and may throw InputError; the queue must outlive the
 * running source. stop() can be called any number of times
 */
class IInputSource {
public:
    virtual ~IInputSource() = default;
    virtual void start(EventQueue& out) = 0;
    virtual void stop() noexcept = 0;
    [[nodiscard]] virtual std::vector<DeviceInfo> devices() const = 0;
};

// producer side, never blocks: a full queue drops the event and counts it
inline bool push_or_drop(EventQueue& queue, Event event, std::uint64_t& dropped) noexcept {
    if (queue.try_push(std::move(event))) {
        return true;
    }
    ++dropped;
    return false;
}

// consumer side: hands over only what is queued at the call, so a busy
// producer can't keep the consumer here
template <std::invocable<const Event&> F>
std::size_t drain(EventQueue& queue, F&& handle) {
    const std::size_t available = queue.size();
    std::size_t taken = 0;
    while (taken < available) {
        const Event* event = queue.front();
        if (event == nullptr) {
            break;
        }
        std::invoke(handle, *event);
        queue.pop();
        ++taken;
    }
    return taken;
}

}

#endif
