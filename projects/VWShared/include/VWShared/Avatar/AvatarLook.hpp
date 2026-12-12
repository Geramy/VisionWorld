#pragma once

#include <VWShared/Avatar/Skeleton.hpp>

#include <array>
#include <cstdint>

namespace vw::avatar {

/// An item in a slot, such as a hair style or a pair of shoes. 0 is nothing.
enum class LookItemId : std::uint32_t {};

/// Which body someone has chosen and what is on it: everything that others need to
/// draw them, apart from the pose. The default is the standard body without anything.
class AvatarLook {
public:
    struct Item {
        LookItemId id{};
        /// Red, green and blue, 0xRRGGBB, multiplied with the colors of the item.
        std::uint32_t tint = 0xFF'FF'FF;

        friend bool operator==(const Item&, const Item&) = default;
    };

    /// From -1 to 1, or from 0 for sliders with one direction. 0 is the standard body.
    [[nodiscard]] float slider(LookSlider slider) const;
    /// Kept in steps of 1/127, and within the range of the slider.
    void set_slider(LookSlider slider, float amount);

    [[nodiscard]] const Item& item(LookSlot slot) const {
        return items_[static_cast<std::size_t>(slot)];
    }
    void wear(LookSlot slot, const Item& item) { items_[static_cast<std::size_t>(slot)] = item; }

    friend bool operator==(const AvatarLook&, const AvatarLook&) = default;

private:
    std::array<std::int8_t, Skeleton::kSliders.size()> sliders_{};
    std::array<Item, Skeleton::kSlots.size()> items_{};
};

}  // namespace vw::avatar
