#pragma once

#include <VWClientCore/Movement/IGround.hpp>

namespace vw::client {

class FlatGround : public IGround<FlatGround> {
private:
    friend IGround<FlatGround>;

    [[nodiscard]] GroundPoint do_at(float, float) const { return {}; }
    [[nodiscard]] float do_sea_level() const { return -100.0F; }
};

}  // namespace vw::client
