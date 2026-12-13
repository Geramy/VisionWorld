#include <VWPhysics/Solver/TouchOrder.hpp>

#include <array>
#include <bit>

namespace vw::physics {

void TouchOrder::sort(std::span<const Touch> touches, std::size_t motions) {
    for (const auto member : members_) {
        places_[member] = 0;
    }
    if (places_.size() < motions) {
        places_.resize(motions);
    }
    members_.assign(1, 0);
    taken_.assign(1, {});
    touches_.clear();
    colours_.clear();
    for (auto touch : touches) {
        touch.a = member_for(touch.a);
        touch.b = member_for(touch.b);
        touches_.push_back(touch);
        colours_.push_back(colour_for(touch));
    }
    sort_by_colour();
}

std::uint32_t TouchOrder::member_for(std::uint32_t motion) {
    if (motion == 0) {
        return 0;
    }
    auto& place = places_[motion];
    if (place == 0) {
        place = static_cast<std::uint32_t>(members_.size());
        members_.push_back(motion);
        taken_.push_back({});
    }
    return place;
}

/// The lowest colour that neither of the two has yet.
std::uint32_t TouchOrder::colour_for(const Touch& touch) {
    auto& a = taken_[touch.a];
    auto& b = taken_[touch.b];
    if (touch.is_a_free && touch.is_b_free) {
        const auto open = ~(a.loose | b.loose);
        if (open == 0) {
            return kNoColour;
        }
        const auto colour = static_cast<std::uint32_t>(std::countr_zero(open));
        a.loose |= std::uint64_t{1} << colour;
        b.loose |= std::uint64_t{1} << colour;
        return colour;
    }
    auto& only = touch.is_a_free ? a : b;
    const auto open = ~only.firm;
    if (open == 0) {
        return kNoColour;
    }
    const auto colour = static_cast<std::uint32_t>(std::countr_zero(open));
    only.firm |= std::uint64_t{1} << colour;
    return kFirmColours + colour;
}

void TouchOrder::sort_by_colour() {
    std::array<std::uint32_t, kAllColours + 1> starts{};
    for (const auto colour : colours_) {
        ++starts[colour + 1];
    }
    phases_.clear();
    for (std::uint32_t colour = 0; colour < kAllColours; ++colour) {
        starts[colour + 1] += starts[colour];
        if (starts[colour + 1] > starts[colour]) {
            phases_.push_back({starts[colour], starts[colour + 1], colour == kNoColour});
        }
    }
    sorted_.resize(touches_.size());
    for (std::size_t i = 0; i < touches_.size(); ++i) {
        sorted_[starts[colours_[i]]++] = touches_[i];
    }
}

}  // namespace vw::physics
