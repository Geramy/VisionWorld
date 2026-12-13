#include <VWClientCore/Ownership/LandBorders.hpp>

namespace vw::client {

LandBorders::Steps LandBorders::carried(const Steps& steps, const SceneMove& move) {
    if (!steps) {
        return nullptr;
    }
    auto moved = *steps;
    for (auto& step : moved) {
        step = {move(step.from), move(step.to)};
    }
    return std::make_shared<const std::vector<OutlineWalk::Step>>(std::move(moved));
}

}  // namespace vw::client
