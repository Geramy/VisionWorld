#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace vw::client {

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

}  // namespace vw::client
