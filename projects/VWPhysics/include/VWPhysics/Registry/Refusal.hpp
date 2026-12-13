#pragma once

#include <cstdint>
#include <string_view>

namespace vw::physics {

/// Why something could not be registered or put into the world.
enum class Refusal : std::uint8_t {
    None,
    NumberTaken,
    UnknownNumber,
    AlreadyRunning,
    BadValue,
    TooSmall,
    TooLarge,
    TooMany,
};

[[nodiscard]] constexpr std::string_view reason(Refusal refusal) {
    switch (refusal) {
        case Refusal::None: return "nothing is wrong";
        case Refusal::NumberTaken: return "something else has this number";
        case Refusal::UnknownNumber: return "nothing is registered under this number";
        case Refusal::AlreadyRunning: return "the world has made its first step";
        case Refusal::BadValue: return "a value is not a number or out of its range";
        case Refusal::TooSmall: return "smaller than a thing can be";
        case Refusal::TooLarge: return "larger than a thing can be";
        case Refusal::TooMany: return "there is no room for more";
    }
    return "";
}

}  // namespace vw::physics
