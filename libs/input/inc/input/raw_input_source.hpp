#ifndef TURRET_INPUT_RAW_INPUT_SOURCE_HPP
#define TURRET_INPUT_RAW_INPUT_SOURCE_HPP

#include <input/source.hpp>

#include <cstdint>
#include <memory>
#include <vector>

namespace input {

/**
 * Windows Raw Input for all connected mice, read in batches on its own thread
 * with a message-only window. Events of every mouse go into one queue;
 * consecutive moves of one mouse within a batch are merged into one event.
 * Only one mouse receiver per process can run at a time
 */
class RawInputSource final : public IInputSource {
public:
    RawInputSource();
    ~RawInputSource() override;

    RawInputSource(const RawInputSource&) = delete;
    RawInputSource& operator=(const RawInputSource&) = delete;

    void start(EventQueue& out) override;
    void stop() noexcept override;
    [[nodiscard]] std::vector<DeviceInfo> devices() const override;

    // events lost because the queue was full
    [[nodiscard]] std::uint64_t dropped() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}

#endif
