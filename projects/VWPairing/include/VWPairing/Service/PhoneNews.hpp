#pragma once

#include <VWPairing/Exchange/ExchangeEnd.hpp>
#include <VWPairing/Keeping/Pair.hpp>
#include <VWPairing/Mode/Sighting.hpp>

#include <optional>
#include <vector>

namespace vw::pairing {

/// Why the person cannot pair now.
enum class PhoneRefusal { None, NoGlasses, SeveralGlasses, NoAnswer, TooManyTries };

/// How things stand, for the page and for ModeChooser.
struct PhoneNews {
    /// False when the person does not let the app look at their network.
    bool may_look = true;
    Glasses sighting = Glasses::None;
    PhoneRefusal refusal = PhoneRefusal::None;
    bool is_pairing = false;
    bool asks_for_number = false;
    bool waits_for_yes = false;
    /// How often the person typed a number that is not that of the glasses.
    int wrong_numbers = 0;
    /// How the last try ended.
    ExchangeEnd end = ExchangeEnd::None;
    std::vector<Pair> pairs;
    /// The name of the pair that is connected.
    std::optional<Bytes32> connected;
    /// The glasses of the person are there, but did not let this phone in.
    bool is_refused = false;
};

}  // namespace vw::pairing
