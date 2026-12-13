#pragma once

#include <VWPhysics/Registry/IGravity.hpp>
#include <VWShared/Globe/Ball.hpp>

namespace vw::loose {

/// Pulls towards the middle of the planet, less the higher something is.
class PlanetGravity : public physics::IGravity<PlanetGravity> {
public:
    static constexpr physics::PartId kId{10};

private:
    friend class physics::IGravity<PlanetGravity>;
    [[nodiscard]] globe::Vector do_pull_at(const globe::Vector& from_centre) const {
        return globe::Ball::gravity_at(from_centre);
    }
};

}  // namespace vw::loose
