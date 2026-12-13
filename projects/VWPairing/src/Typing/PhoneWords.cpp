#include <VWPairing/Typing/PhoneWords.hpp>

#include <VWPairing/Typing/TextLimits.hpp>
#include <VWPairing/Typing/WordReader.hpp>
#include <VWPairing/Typing/WordWriter.hpp>

namespace vw::pairing {
namespace {

struct Writer {
    static Bytes with_state(LinkWord word, const FieldState& state, std::string_view text) {
        return WordWriter{word}.number(state.field).number(state.edits).number(state.change).text(text).bytes();
    }

    Bytes operator()(const OpenWord& word) const {
        return WordWriter{LinkWord::Open}.number(word.field).bytes();
    }
    Bytes operator()(const TypeWord& word) const {
        return with_state(LinkWord::Type, word.state, word.text);
    }
    Bytes operator()(const SubmitWord& word) const {
        return with_state(LinkWord::Submit, word.state, {});
    }
    Bytes operator()(const SayWord& word) const {
        return WordWriter{LinkWord::Say}.number(word.number).text(word.text).bytes();
    }
};

FieldState read_state(WordReader& from) {
    FieldState state;
    state.field = from.number();
    state.edits = from.number();
    state.change = from.number();
    return state;
}

}  // namespace

Bytes to_bytes(const PhoneWord& word) {
    return std::visit(Writer{}, word);
}

std::optional<PhoneWord> read_phone_word(View message) {
    if (message.empty()) {
        return std::nullopt;
    }
    WordReader from{message};
    std::optional<PhoneWord> word;
    switch (static_cast<LinkWord>(message[0])) {
        case LinkWord::Open:
            word = OpenWord{from.number()};
            break;
        case LinkWord::Type: {
            const auto state = read_state(from);
            word = TypeWord{state, from.rest(TextLimits::kField)};
            break;
        }
        case LinkWord::Submit:
            word = SubmitWord{read_state(from)};
            break;
        case LinkWord::Say: {
            const auto number = from.number();
            word = SayWord{number, from.rest(TextLimits::kSpeech)};
            break;
        }
        default:
            return std::nullopt;
    }
    return from.is_over() ? word : std::nullopt;
}

}  // namespace vw::pairing
