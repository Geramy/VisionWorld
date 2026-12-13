#pragma once

#include <VWPhysics/Registry/IGround.hpp>

#include <algorithm>
#include <span>

namespace vw::loose::test {

class LevelLand : public physics::IGround<LevelLand> {
public:
    static constexpr physics::PartId kId{20};

private:
    friend class physics::IGround<LevelLand>;
    [[nodiscard]] bool do_heights(const physics::GroundWindow&, std::span<float> heights) const {
        std::ranges::fill(heights, 0.0F);
        return true;
    }
};

}  // namespace vw::loose::test
