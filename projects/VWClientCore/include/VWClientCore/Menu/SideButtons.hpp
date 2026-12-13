#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vw::client {

/// The round buttons in the view, from left to right, or from top to bottom at its side. Each
/// opens a page of the menu. To add one, name it here; it shows as soon as its page is there.
struct SideButtons {
    struct Button {
        std::string_view name;
        /// An SF Symbol.
        std::string_view symbol;
        /// The first of these that exists opens. "" is the menu's first page.
        std::array<std::string_view, 2> pages;
    };

    static constexpr std::array kAll{
        Button{"menu", "line.3.horizontal", {""}},
        Button{"friends", "person.2.fill", {"friends", "people"}},
        Button{"chat", "bubble.left.fill", {"chat", "chat"}},
        Button{"avatar", "person.crop.circle.fill", {"avatar", "avatar"}},
        Button{"inventory", "backpack.fill", {"inventory", "inventory"}},
        Button{"build", "hammer.fill", {"build", "build"}},
    };

    /// 3 degrees across, like the folded map. Eyes need at least 1.4, which is 60 points.
    static constexpr float kRadiusMetres = 0.046F;

    struct Shown {
        /// Its place in kAll.
        std::size_t number;
        std::string_view page;
    };

    /// Those that have something to open, when these are all pages.
    [[nodiscard]] static std::vector<Shown> with(const std::vector<std::string>& pages);

    /// Which button stands for the page.
    [[nodiscard]] static std::optional<std::size_t> button_of(std::string_view page);
};

}  // namespace vw::client
