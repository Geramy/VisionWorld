#pragma once

#include <VWClientCore/Options/Target.hpp>

#include <cstdint>
#include <functional>
#include <string>

namespace vw::client {

/// Where an option stands in the list.
enum class OptionPlace : std::uint8_t {
    /// What most people want from this thing, such as to sit on a chair.
    First,
    Middle,
    /// What only its owner does, such as to move or delete it.
    Owner,
};

/// One thing that the player can do with what they look at.
struct Option {
    /// Never shown, and different for each option.
    std::string id{};
    /// In English. The app translates it.
    std::string name{};
    /// The name of an SF Symbol.
    std::string symbol{};
    OptionPlace place = OptionPlace::Middle;
    /// Whether it can be done now. An option that cannot is not shown.
    std::function<bool(const Target&)> applies{};
    std::function<void(const Target&)> act{};
};

}  // namespace vw::client
