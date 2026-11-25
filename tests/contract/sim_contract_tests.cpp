#include "link_contract.hpp"

#include <transport/sim_turret_link.hpp>

#include <memory>

namespace contract {

INSTANTIATE_TEST_SUITE_P(
    Sim,
    LinkContract,
    testing::Values(LinkFactory{
        .name = "Sim",
        .make = [] { return std::make_unique<transport::SimTurretLink>(); },
        .can_fire = true,
    }),
    factory_name
);

}
