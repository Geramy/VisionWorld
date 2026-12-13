#pragma once

#include <VWShared/Avatar/Skeleton.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vw::avatar {

/// An item in a slot, such as a hair style or a pair of shoes. 0 is what the person came with.
enum class LookItemId : std::uint32_t {};

/// Which body someone has chosen and what is on it: everything that others need to
/// draw them, apart from the pose. It starts from one of the people that came with the
/// app, and the default changes nothing about them.
class AvatarLook {
public:
    static constexpr std::uint32_t kAsMade = 0xFF'FF'FF;
    static constexpr std::size_t kMaxPersonName = 24;

    struct Item {
        LookItemId id{};
        /// The color that it has on average, as seen on a screen: 0xRRGGBB.
        std::uint32_t tint = kAsMade;

        friend bool operator==(const Item&, const Item&) = default;
    };

    /// Empty for someone who has not chosen; see Cast. An app may not know the name.
    [[nodiscard]] const std::string& person() const { return person_; }
    /// False, and nothing changes, for what cannot be a name.
    bool set_person(std::string_view name);

    /// From -1 to 1, or from 0 for sliders with one direction. 0 is as the person came.
    [[nodiscard]] float slider(LookSlider slider) const;
    /// Kept in steps of 1/127, and within the range of the slider.
    void set_slider(LookSlider slider, float amount);
    /// Whether any of them makes the body another one than the person came with.
    [[nodiscard]] bool has_sliders() const;

    [[nodiscard]] const Item& item(LookSlot slot) const {
        return items_[static_cast<std::size_t>(slot)];
    }
    void wear(LookSlot slot, const Item& item) { items_[static_cast<std::size_t>(slot)] = item; }

    /// The name of the SkinFile of a skin that somebody painted. Empty for the skin that the
    /// person came with, which also shows where the painted one is see-through.
    [[nodiscard]] const std::optional<Sha256::Digest>& painted_skin() const { return painted_skin_; }
    void set_painted_skin(const std::optional<Sha256::Digest>& name) { painted_skin_ = name; }

    friend bool operator==(const AvatarLook&, const AvatarLook&) = default;

private:
    std::string person_;
    std::array<std::int8_t, Skeleton::kSliders.size()> sliders_{};
    std::array<Item, Skeleton::kSlots.size()> items_{};
    std::optional<Sha256::Digest> painted_skin_;
};

}  // namespace vw::avatar
