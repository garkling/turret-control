#ifndef TURRET_TRANSPORT_SIM_TURRET_LINK_HPP
#define TURRET_TRANSPORT_SIM_TURRET_LINK_HPP

#include <transport/sim_model.hpp>
#include <transport/sim_params.hpp>

#include <turret/contract.hpp>

#include <functional>
#include <mutex>
#include <optional>
#include <stop_token>
#include <thread>

namespace transport {

/**
 * Simulated turret behind ITurretLink
 */
class SimTurretLink final : public turret::ITurretLink {
public:
    // blocks until the deadline
    using Waiter = std::function<void(turret::Clock::time_point)>;

    explicit SimTurretLink(const SimParams& params = {}, Waiter wait_until = {});
    ~SimTurretLink() override;

    SimTurretLink(const SimTurretLink&) = delete;
    SimTurretLink& operator=(const SimTurretLink&) = delete;

    // starts the simulation; on a connected link it starts over
    turret::Capabilities connect() override;
    // stops the simulation, the next poll() reports Disconnected
    void disconnect() noexcept override;
    // ignored while disconnected
    void send(const turret::Command& cmd) override;
    std::optional<turret::State> poll() override;

private:
    void run(const std::stop_token& stop);

    SimParams params_;
    Waiter wait_until_;

    std::mutex mutex_;
    std::optional<SimModel> model_;
    std::optional<turret::State> fresh_;

    std::jthread thread_;
};

}

#endif
