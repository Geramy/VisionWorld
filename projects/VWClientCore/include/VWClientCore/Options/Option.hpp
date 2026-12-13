#pragma once

#include <VWClientCore/Options/Target.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace vw::client {

/// Where an option stands in the list.
enum class OptionPlace : std::uint8_t {
    /// What most people want from this thing, such as to sit on a chair.
    First,
    Middle,
    /// What only its owner does, such as to move or delete it.
    Owner,
    /// What nobody should need, such as to report it.
    Last,
};

/// One thing that the player can do with what they look at.
struct Option {
    /// Never shown, and different for each option.
    std::string id{};
    /// In English. The app translates it.
    std::string name{};
    /// Takes the place of `name` when that depends on what the player looks at.
    std::function<std::string(const Target&)> name_for{};
    /// The name of an SF Symbol.
    std::string symbol{};
    /// For a square of land: the app shows how wide it is, in the units of the player's
    /// region, in place of the name.
    std::int32_t square_metres_wide = 0;
    OptionPlace place = OptionPlace::Middle;
    /// Whether it can be done now; without this it always can. An option that cannot is not
    /// shown.
    std::function<bool(const Target&)> applies{};
    std::function<void(const Target&)> act{};
    /// What is to be chosen next, such as how large a piece. It takes the place of the
    /// first list. `act`, if there is one, is called before that.
    std::function<std::vector<Option>(const Target&)> steps{};
    /// What to know before choosing one of the steps. In English, two short lines at most.
    std::string note{};
    /// The part of the city that this is about. Its border is shown before it is chosen.
    land::TileSet piece{};

    /// This can change while the player still reads the list.
    [[nodiscard]] bool is_possible(const Target& target) const {
        return !applies || applies(target);
    }
};

}  // namespace vw::client
