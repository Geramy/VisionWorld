#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <variant>

namespace vw::pairing {

/// What a field held when the phone wrote to it. The glasses do nothing for a phone that does
/// not know what is in the field now.
struct FieldState {
    std::uint32_t field = 0;
    /// How often somebody else than this phone has changed the text.
    std::uint32_t edits = 0;
    /// The last change of this phone that is in it.
    std::uint32_t change = 0;

    [[nodiscard]] bool operator==(const FieldState&) const = default;
};

/// The person has touched the phone's field, and so asks for the text that is in it already.
struct OpenWord {
    std::uint32_t field = 0;
};

/// The whole text after a change. `state.change` is the number of this one.
struct TypeWord {
    FieldState state;
    std::string text;
};

/// The button beside the field, for the text of that state only.
struct SubmitWord {
    FieldState state;
};

/// Something for people nearby. The glasses answer with the same number.
struct SayWord {
    std::uint32_t number = 0;
    std::string text;
};

using PhoneWord = std::variant<OpenWord, TypeWord, SubmitWord, SayWord>;

[[nodiscard]] Bytes to_bytes(const PhoneWord& word);
/// Empty for everything that a phone never says.
[[nodiscard]] std::optional<PhoneWord> read_phone_word(View message);

}  // namespace vw::pairing
