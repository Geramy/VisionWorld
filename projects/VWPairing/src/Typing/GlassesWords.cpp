#include <VWPairing/Typing/GlassesWords.hpp>

#include <VWPairing/Typing/TextLimits.hpp>
#include <VWPairing/Typing/WordReader.hpp>
#include <VWPairing/Typing/WordWriter.hpp>

namespace vw::pairing {
namespace {

constexpr std::uint8_t kManyLines = 1;
constexpr std::uint8_t kIsEmpty = 2;
constexpr std::uint8_t kWithText = 4;
constexpr std::uint8_t kAllMarks = kManyLines | kIsEmpty | kWithText;

constexpr std::uint8_t kInWorld = 1;
constexpr std::uint8_t kMaySpeak = 2;

struct Writer {
    Bytes operator()(const FieldWord& word) const {
        const auto marks = static_cast<std::uint8_t>((word.has_many_lines ? kManyLines : 0) |
                                                     (word.is_empty ? kIsEmpty : 0) |
                                                     (word.text ? kWithText : 0));
        return WordWriter{LinkWord::Field}
            .number(word.state.field)
            .number(word.state.edits)
            .number(word.state.change)
            .byte(static_cast<std::uint8_t>(word.button))
            .byte(marks)
            .byte(static_cast<std::uint8_t>(word.label.size()))
            .text(word.label)
            .text(word.text.value_or(""))
            .bytes();
    }
    Bytes operator()(const NoFieldWord& word) const {
        const auto marks = static_cast<std::uint8_t>((word.is_in_world ? kInWorld : 0) |
                                                     (word.may_speak ? kMaySpeak : 0));
        return WordWriter{LinkWord::NoField}.byte(marks).bytes();
    }
    Bytes operator()(const SaidWord& word) const {
        return WordWriter{LinkWord::Said}
            .number(word.number)
            .byte(static_cast<std::uint8_t>(word.answer))
            .bytes();
    }
};

std::optional<GlassesWord> read_field(WordReader& from) {
    FieldWord word;
    word.state.field = from.number();
    word.state.edits = from.number();
    word.state.change = from.number();
    const auto button = from.byte();
    const auto marks = from.byte();
    word.label = from.text(from.byte(), TextLimits::kLabel);
    const auto text = from.rest(TextLimits::kField);
    const bool has_text = (marks & kWithText) != 0;
    if (button > static_cast<std::uint8_t>(FieldButton::Send) || (marks & ~kAllMarks) != 0 ||
        (!has_text && !text.empty())) {
        return std::nullopt;
    }
    word.button = static_cast<FieldButton>(button);
    word.has_many_lines = (marks & kManyLines) != 0;
    word.is_empty = (marks & kIsEmpty) != 0;
    if (has_text) {
        word.text = text;
    }
    return word;
}

}  // namespace

Bytes to_bytes(const GlassesWord& word) {
    return std::visit(Writer{}, word);
}

std::optional<GlassesWord> read_glasses_word(View message) {
    if (message.empty()) {
        return std::nullopt;
    }
    WordReader from{message};
    std::optional<GlassesWord> word;
    switch (static_cast<LinkWord>(message[0])) {
        case LinkWord::Field:
            word = read_field(from);
            break;
        case LinkWord::NoField: {
            const auto marks = from.byte();
            if ((marks & ~(kInWorld | kMaySpeak)) == 0) {
                word = NoFieldWord{(marks & kInWorld) != 0, (marks & kMaySpeak) != 0};
            }
            break;
        }
        case LinkWord::Said: {
            const auto number = from.number();
            const auto answer = from.byte();
            if (answer <= static_cast<std::uint8_t>(SayAnswer::NotAllowed)) {
                word = SaidWord{number, static_cast<SayAnswer>(answer)};
            }
            break;
        }
        default:
            return std::nullopt;
    }
    return from.is_over() ? word : std::nullopt;
}

}  // namespace vw::pairing
