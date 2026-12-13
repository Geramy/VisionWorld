#pragma once

#include <VWNature/Land/UsualWorld.hpp>

namespace vw::client {

/// The land to show without a server. It is worked out from when this is made, so that it is
/// there when the player enters, and stays for their next visit.
class LandAhead {
public:
    LandAhead() { generator_.prepare_around(nature::UsualWorld::start()); }

    [[nodiscard]] const nature::LandGenerator& generator() const { return generator_; }

private:
    nature::LandGenerator generator_ = nature::UsualWorld::land();
};

}  // namespace vw::client
