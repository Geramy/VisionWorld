#pragma once

#include <VWClientCore/Options/Target.hpp>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace vw::client {

class OptionSheet;

/// What the options look like, for whoever paints them.
struct OptionPage {
    struct Row {
        /// In English. The app translates it.
        std::string name;
        /// The name of an SF Symbol.
        std::string symbol;
        /// As in Option.
        std::int32_t square_metres_wide = 0;
    };

    /// Tells one page from the next.
    std::uint32_t number = 0;
    /// What it is that they are for, in English or a name.
    std::string title;
    /// Empty where it has no name.
    std::string city;
    float metres_away = 0.0F;
    /// Stands above the rows. In English, and mostly empty.
    std::string note{};
    std::vector<Row> rows;
};

/// The page for a thing. `step` is the name of the option whose steps `sheet` has, if any.
[[nodiscard]] OptionPage page_of(const Target& target, std::string_view step,
                                 const OptionSheet& sheet, std::uint32_t number);

}  // namespace vw::client
