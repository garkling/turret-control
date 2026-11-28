#include "pipeline.hpp"

#include "logging.hpp"

#include <spdlog/spdlog.h>

#include <exception>

namespace {

std::unique_ptr<session::SessionWriter> open_session(const std::optional<std::filesystem::path>& path) {
    if (!path) {
        return nullptr;
    }
    try {
        auto writer = std::make_unique<session::SessionWriter>(*path, turret::Clock::now());
        spdlog::info("recording session to {}", to_utf8(*path));
        return writer;
    } catch (const std::exception& error) {
        spdlog::error("session not recorded: {}", error.what());
        return nullptr;
    }
}

}

Pipeline::Pipeline(const std::optional<std::filesystem::path>& session)
    : queue_(input::default_queue_capacity),
      sim_({}, [this](const turret::Clock::time_point deadline) { sim_timer_.wait_until(deadline); }),
      writer_(open_session(session)),
      recording_(writer_ ? std::make_unique<session::RecordingLink>(sim_, *writer_) : nullptr),
      tap_(writer_ ? std::make_unique<session::RecordingTap>(*writer_) : nullptr),
      link_(recording_ ? static_cast<turret::ITurretLink&>(*recording_) : sim_),
      caps_(link_.connect()),
      controller_(queue_, link_, caps_, {}, tap_.get()),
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
