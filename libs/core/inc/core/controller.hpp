#ifndef TURRET_CORE_CONTROLLER_HPP
#define TURRET_CORE_CONTROLLER_HPP

#include <core/fire_controller.hpp>
#include <core/motion_profile.hpp>
#include <core/positional_mapper.hpp>
#include <core/settings.hpp>
#include <core/snapshot.hpp>
#include <core/stats.hpp>
#include <core/tap.hpp>

#include <input/event.hpp>
#include <input/source.hpp>
#include <turret/contract.hpp>

#include <array>
#include <cstdint>
#include <mutex>
#include <optional>

namespace core {

/**
 * One control tick: input events -> PositionalMapper -> MotionProfile ->
 * FireController -> Command, sent at the command rate; the newest State goes
 * into the Snapshot. tick() runs on the control thread only; set_active(),
 * set_settings(), snapshot() and take_stats() may be called from any thread.
 * While inactive the mouse doesn't move the target, commands go out with
 * enabled = false and nothing fires. On activation the target starts from the
 * turret's reported angle, so the turret doesn't jump.
 * An optional tap sees the input, activation and settings, for recording
 */
class Controller {
public:
    Controller(
        input::EventQueue& events,
        turret::ITurretLink& link,
        const turret::Capabilities& capabilities,
        const Settings& settings = {},
        ITap* tap = nullptr
    );

    void tick(turret::Clock::time_point now);

    void set_active(bool active);
    void set_settings(const Settings& settings);
    [[nodiscard]] Snapshot snapshot() const;
    // counts since the previous call, then starts over
    [[nodiscard]] Stats take_stats();

private:
    struct Sent {
        std::uint32_t seq = 0;
        turret::Clock::time_point stamp{};
    };

    void apply_requests(turret::Clock::time_point now, bool first);
    void poll_link(turret::Clock::time_point now);
    void handle(const input::Event& event);
    void send(turret::Clock::time_point now, Aim setpoint);
    void publish(turret::Clock::time_point now, Aim setpoint);

    input::EventQueue& events_;
    turret::ITurretLink& link_;
    ITap* tap_;
    turret::Limits limits_;
    bool reports_angle_;
    Settings settings_;
    PositionalMapper mapper_;
    MotionProfile profile_;
    FireController fire_;

    bool active_ = false;
    std::optional<turret::State> state_;
    std::optional<turret::Clock::time_point> last_tick_;
    turret::Clock::time_point next_send_{};
    turret::Clock::duration send_period_{};
    std::uint32_t seq_ = 0;
    std::uint8_t pending_fire_ = 0;
    std::optional<turret::Clock::time_point> oldest_input_;
    std::optional<turret::Clock::duration> input_latency_;
    std::optional<turret::Clock::duration> link_latency_;
    std::uint32_t last_ack_ = 0;
    std::array<Sent, 64> sent_{};
    Stats tick_stats_;

    // shared with other threads
    mutable std::mutex mutex_;
    std::optional<Settings> requested_settings_;
    bool requested_active_ = false;
    Snapshot snapshot_;
    Stats stats_;
};

}

#endif
