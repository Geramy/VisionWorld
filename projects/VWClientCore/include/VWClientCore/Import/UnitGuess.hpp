#pragma once

#include <array>
#include <string_view>

namespace vw::client {

/// Files say how long something is but often not in what. People mostly make things that are
/// about as large as themselves.
struct UnitGuess {
    struct Unit {
        std::string_view name;
        float metres;
    };
    static constexpr std::array kUnits{Unit{"metres", 1.0F}, Unit{"centimetres", 0.01F},
                                       Unit{"inches", 0.0254F}, Unit{"millimetres", 0.001F}};

    /// The unit that makes something of `longest_side` units most like a thing of 1 m. Inches
    /// are never guessed: they cannot be told from centimetres.
    [[nodiscard]] static const Unit& of(float longest_side);
};

}  // namespace vw::client
