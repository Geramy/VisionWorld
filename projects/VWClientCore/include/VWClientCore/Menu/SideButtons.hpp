#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vw::client {

/// The round buttons in the view, from left to right. Each opens a page of the menu. To add
/// one, name it here; it shows as soon as its page is there.
struct SideButtons {
    /// A headset hides all but the first one in a bar; see MenuBar. Screens have a row.
    enum class Form { Row, Bar };

    struct Button {
        std::string_view name;
        /// An SF Symbol.
        std::string_view symbol;
        /// The first of these that exists opens. "" is the menu's first page.
        std::array<std::string_view, 2> pages;
        /// Below it in the bar.
        std::string_view title;
        bool is_only_in_bar;
        /// Switches something in the view on or off, so the bar stays open to show it.
        bool is_switch;
    };

    /// No page, but the round map in the view.
    static constexpr std::string_view kMap = "map";
    /// A page with more about them, but the button itself shows and hides them.
    static constexpr std::string_view kWaypoints = "waypoints";

    static constexpr std::array kAll{
        Button{"menu", "line.3.horizontal", {""}, "", false, false},
        Button{"friends", "person.2.fill", {"friends", "people"}, "Friends", false, false},
        Button{"chat", "bubble.left.fill", {"chat", "chat"}, "Chat", false, false},
        Button{"avatar", "person.crop.circle.fill", {"avatar", "avatar"}, "Avatar", false, false},
        Button{"inventory", "backpack.fill", {"inventory", "inventory"}, "Inventory", false, false},
        Button{"build", "hammer.fill", {"build", "build"}, "Build", false, false},
        Button{"open_map", "map.fill", {kMap, kMap}, "Map", true, true},
        Button{"waypoints", "signpost.right.fill", {kWaypoints, kWaypoints}, "Waypoints", true, true},
        Button{"settings", "gearshape.fill", {"settings", "settings"}, "Settings", true, false},
        Button{"more", "ellipsis", {""}, "More", true, false},
    };
    static constexpr auto kInRow = static_cast<std::size_t>(
        std::ranges::count(kAll, false, &Button::is_only_in_bar));

    /// 3 degrees across, like the folded map. Eyes need at least 1.4, which is 60 points.
    static constexpr float kRadiusMetres = 0.046F;
    /// What each takes of the bar, so that its name fits: 4.6 degrees.
    static constexpr float kHalfSlotMetres = 0.0703F;

    struct Shown {
        /// Its place in kAll.
        std::size_t number;
        std::string_view page;
    };

    /// Those that have something to open, when these are all pages.
    [[nodiscard]] static std::vector<Shown> with(const std::vector<std::string>& pages,
                                                 Form form = Form::Row);

    /// Which button stands for the page.
    [[nodiscard]] static std::optional<std::size_t> button_of(std::string_view page);
};

}  // namespace vw::client
