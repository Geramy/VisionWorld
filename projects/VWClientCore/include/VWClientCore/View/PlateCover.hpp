#pragma once

#include <VWClientCore/View/RoundTarget.hpp>

#include <vector>

namespace vw::client {

/// The round things that hang in front of a player, such as buttons. Plates with
/// text in the world fade behind them, because two texts on top of each other can both not
/// be read.
class PlateCover {
public:
    /// Its middle, and from there the way to its right and its upper edge, in metres.
    struct Plate {
        wire::Vec3 centre;
        wire::Vec3 right;
        wire::Vec3 up;
    };

    void clear() { things_.clear(); }
    /// In the same space as the plates and the eye.
    void add(const RoundTarget& thing) { things_.push_back(thing); }

    /// How much of `plate` may show, from 0 to 1. `eye` is the point between both eyes.
    [[nodiscard]] float left_of(const Plate& plate, const wire::Vec3& eye) const;

private:
    std::vector<RoundTarget> things_;
};

}  // namespace vw::client
