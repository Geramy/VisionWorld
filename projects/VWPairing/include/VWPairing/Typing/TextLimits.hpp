#pragma once

#include <cstddef>

namespace vw::pairing {

/// How long the texts are that go between phone and glasses, in bytes.
struct TextLimits {
    /// As much as a note holds.
    static constexpr std::size_t kField = 4096;
    /// As MessageText has it.
    static constexpr std::size_t kSpeech = 2000;
    static constexpr std::size_t kLabel = 64;

    /// The longest message between paired devices: a full FieldWord, with the word itself, three
    /// numbers and three bytes before the texts.
    static constexpr std::size_t kMessage = 1 + 3 * 4 + 3 + kLabel + kField;
};

}  // namespace vw::pairing
