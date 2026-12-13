#pragma once

#include <VWClientCore/Hud/HudFrame.hpp>
#include <VWClientCore/Hud/HudItem.hpp>
#include <VWClientCore/Hud/HudLayout.hpp>

#include <optional>
#include <string_view>
#include <vector>

namespace vw::client {

/// Where something is in the view: how far to the left and upwards of its middle, in
/// radians, and how far away.
struct HudPlace {
    float yaw = 0.0F;
    float pitch = 0.0F;
    float metres = 0.0F;
    /// It does not stick to the view, but comes after it as HudFollow says.
    bool follows = false;
    /// How much it leans to the left, in radians, where a row is not level.
    float roll = 0.0F;
};

/// Shares out the room at the points of the player's view.
class HudBoard {
public:
    /// Also moves or resizes what its owner has put there under that name.
    void put(const HudItem& item);
    void take_off(std::string_view name, HudOwner owner = {});

    /// False hides everything but what is always shown.
    void show(bool is_shown);
    [[nodiscard]] bool is_shown() const { return is_shown_; }

    /// How far out everything may be.
    void fit(const HudFrame& frame);

    /// For a device with another view than a headset.
    void lay_out(const HudLayout& layout, const HudFrame& frame);
    [[nodiscard]] const HudLayout& layout() const { return layout_; }

    /// Where the middle of a thing is. Empty when it is hidden, has no room at its
    /// point, or is not there.
    [[nodiscard]] std::optional<HudPlace> place_of(std::string_view name,
                                                   HudOwner owner = {}) const;

    /// Something that is shown keeps the row awake; see HudWake.
    [[nodiscard]] bool wakes_row() const;

private:
    struct Hung {
        HudItem item;
        /// Empty when there is no room.
        std::optional<HudPlace> place;
    };

    [[nodiscard]] std::vector<Hung>::iterator find(std::string_view name, HudOwner owner);
    void line_up();
    void line_up_points();
    void line_up_row(const HudRow& row);
    [[nodiscard]] bool may_show(const HudItem& item) const;
    [[nodiscard]] bool is_in_row(const HudItem& item) const { return item.is_in_row && layout_.row; }

    /// Those that come first at their point stand first.
    std::vector<Hung> hung_;
    HudFrame frame_;
    HudLayout layout_;
    bool is_shown_ = true;
};

}  // namespace vw::client
