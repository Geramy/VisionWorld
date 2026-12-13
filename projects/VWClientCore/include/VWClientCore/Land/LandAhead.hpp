#pragma once

#include <VWNature/Planet/LandMaker.hpp>
#include <VWNature/Planet/Places.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <utility>

namespace vw::client {

/// The land to show without a server. It is worked out from when this is made, so that it is
/// there when the player enters, and stays for their next visit.
class LandAhead {
public:
    explicit LandAhead(nature::LandMaker land = nature::LandMaker{}) : land_(std::move(land)) {
        land_.prepare_around(start());
    }

    /// Where newcomers arrive, and where a player without a server begins.
    [[nodiscard]] static wire::WorldPosition start() {
        return position_of(globe::Place::above(nature::Places::first_start(nature::Places::usual()).direction, 0.0));
    }
    [[nodiscard]] const nature::LandMaker& land() const { return land_; }

private:
    nature::LandMaker land_;
};

}  // namespace vw::client
