#ifndef TURRET_CORE_POSITIONAL_MAPPER_HPP
#define TURRET_CORE_POSITIONAL_MAPPER_HPP

#include <core/limits.hpp>
#include <core/settings.hpp>

#include <input/event.hpp>
#include <turret/contract.hpp>

namespace core {

/**
 * Positional mapping, like aiming in a shooter: mouse counts move the target
 * angle. Sensitivity is cm of travel per 360° of yaw, so it doesn't depend on
 * the mouse's DPI. Mouse away from the user raises the barrel unless pitch is
 * inverted. The target always stays within the limits
 */
class PositionalMapper {
public:
    PositionalMapper(const Settings& settings, const turret::Limits& limits);

    void configure(const Settings& settings);
    void move(const input::Move& move) noexcept;
    void reset(Aim target) noexcept;

    [[nodiscard]] Aim target() const noexcept {
        return target_;
    }

private:
    turret::Limits limits_;
    double yaw_per_count_ = 0;
    double pitch_per_count_ = 0;
    Aim target_;
};

}

#endif
