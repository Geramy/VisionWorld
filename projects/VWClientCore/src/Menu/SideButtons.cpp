#include <VWClientCore/Menu/SideButtons.hpp>

#include <algorithm>

namespace vw::client {

std::vector<SideButtons::Shown> SideButtons::with(const std::vector<std::string>& pages, Form form) {
    std::vector<Shown> shown;
    for (std::size_t i = 0; i < kAll.size(); ++i) {
        if (kAll[i].is_only_in_bar && form != Form::Bar) {
            continue;
        }
        const auto& wanted = kAll[i].pages;
        const auto page = std::ranges::find_if(wanted, [&](std::string_view name) {
            return name.empty() || name == kMap || std::ranges::find(pages, name) != pages.end();
        });
        if (page != wanted.end()) {
            shown.push_back({i, *page});
        }
    }
    return shown;
}

std::optional<std::size_t> SideButtons::button_of(std::string_view page) {
    const auto found = std::ranges::find_if(kAll, [&](const Button& button) {
        return std::ranges::find(button.pages, page) != button.pages.end();
    });
    return found != kAll.end() ? std::optional{static_cast<std::size_t>(found - kAll.begin())}
                               : std::nullopt;
}

}  // namespace vw::client
