#pragma once

#include <VWPairing/Typing/PhoneWords.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <variant>

namespace vw::pairing {

/// The button beside a field.
enum class FieldButton : std::uint8_t { None = 0, Done = 1, Send = 2 };

/// The field that is open on the glasses.
struct FieldWord {
    FieldState state;
    FieldButton button = FieldButton::None;
    bool has_many_lines = false;
    /// What the person would read beside it, such as "Message to everyone nearby".
    std::string label;
    /// Whether there is text in it. The text itself comes only to a phone that has opened it.
    bool is_empty = true;
    std::optional<std::string> text = std::nullopt;
};

/// No field is open.
struct NoFieldWord {
    /// Somebody is in the world with the glasses.
    bool is_in_world = false;
    /// Whether the phone may say something to people nearby now.
    bool may_speak = false;
};

enum class SayAnswer : std::uint8_t { Said = 0, NotNow = 1, NotAllowed = 2 };

struct SaidWord {
    std::uint32_t number = 0;
    SayAnswer answer = SayAnswer::Said;
};

using GlassesWord = std::variant<FieldWord, NoFieldWord, SaidWord>;

[[nodiscard]] Bytes to_bytes(const GlassesWord& word);
/// Empty for everything that glasses never say.
[[nodiscard]] std::optional<GlassesWord> read_glasses_word(View message);

}  // namespace vw::pairing
