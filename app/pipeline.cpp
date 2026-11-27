#include "pipeline.hpp"

#include <spdlog/spdlog.h>

Pipeline::Pipeline()
    : queue_(input::default_queue_capacity),
      link_({}, [this](const turret::Clock::time_point deadline) { sim_timer_.wait_until(deadline); }),
      caps_(link_.connect()),
      controller_(queue_, link_, caps_),
      loop_(loop_timer_, [this](const turret::Clock::time_point now) { controller_.tick(now); }) {
    spdlog::info(
        "link '{}' ({}): yaw {}..{} deg, pitch {}..{} deg, {} deg/s, reports angle: {}",
        caps_.name, caps_.firmware,
        caps_.limits.yaw_min_deg, caps_.limits.yaw_max_deg,
        caps_.limits.pitch_min_deg, caps_.limits.pitch_max_deg,
        caps_.limits.max_rate_dps, caps_.reports_angle
    );

    input_.start(queue_);
    for (const input::DeviceInfo& device : input_.devices()) {
        spdlog::info("mouse {:#x}: {}", device.id, device.name);
    }
    loop_.start();
}

Pipeline::~Pipeline() {
    loop_.stop();
    input_.stop();
    link_.disconnect();
    spdlog::info("stopped: {} late control ticks, {} input events dropped", loop_.late_ticks(), input_.dropped());
}
