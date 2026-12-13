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
    };

    /// Tells one page from the next.
    std::uint32_t number = 0;
    /// What it is that they are for, in English or a name.
    std::string title;
    /// Empty where it has no name.
    std::string city;
    float metres_away = 0.0F;
    std::vector<Row> rows;
};

/// The page for a thing. `step` is the option whose steps `sheet` has, if any.
[[nodiscard]] OptionPage page_of(const Target& target, std::string_view step,
                                 const OptionSheet& sheet, std::uint32_t number);

}  // namespace vw::client
