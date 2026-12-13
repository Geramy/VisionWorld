#include <VWClientCore/Options/OptionPage.hpp>

#include <VWClientCore/Options/OptionSheet.hpp>

#include <utility>

namespace vw::client {

OptionPage page_of(const Target& target, std::string_view step, const OptionSheet& sheet,
                   std::uint32_t number) {
    const bool is_person = target.player != PlayerId{};
    std::string title = is_person ? "This person" : "This place";
    if (!step.empty()) {
        title = step;
    } else if (target.land && target.thing == ThingId{}) {
        title = target.land->title();
    } else if (!target.name.empty()) {
        title = target.name;
    }
    OptionPage page{.number = number,
                    .title = std::move(title),
                    .city = target.land && target.land->city ? target.land->city->name : "",
                    // People walk on, and everyone sees how far away they are.
                    .metres_away = is_person ? 0.0F : target.metres_away,
                    .note = {},
                    .rows = {}};
    for (const auto& option : sheet.shown()) {
        page.rows.push_back({option.name, option.symbol, option.square_metres_wide});
    }
    if (sheet.has_more()) {
        page.rows.push_back({"More", "ellipsis"});
    }
    return page;
}

}  // namespace vw::client
