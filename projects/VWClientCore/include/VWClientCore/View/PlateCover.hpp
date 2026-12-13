#pragma once

#include <VWClientCore/View/RoundTarget.hpp>

#include <vector>

namespace vw::client {

/// What hangs in front of a player: round things such as buttons, and long texts. Plates
/// with text in the world fade behind them, because two texts on top of each other can
/// both not be read.
class PlateCover {
public:
    /// Its middle, and from there the way to its right and its upper edge, in metres.
    struct Plate {
        wire::Vec3 centre;
        wire::Vec3 right;
        wire::Vec3 up;
    };

    void clear() {
        things_.clear();
        texts_.clear();
    }
    /// In the same space as the plates and the eye.
    void add(const RoundTarget& thing) { things_.push_back(thing); }
    /// Covers plates that are clearly further away, as much as `opacity` says.
    void add(const Plate& text, float opacity) { texts_.push_back({text, opacity}); }

    /// How much of `plate` may show, from 0 to 1. `eye` is the point between both eyes.
    [[nodiscard]] float left_of(const Plate& plate, const wire::Vec3& eye) const;

private:
    struct Text {
        Plate plate;
        float opacity;
    };

    std::vector<RoundTarget> things_;
    std::vector<Text> texts_;
};

}  // namespace vw::client
