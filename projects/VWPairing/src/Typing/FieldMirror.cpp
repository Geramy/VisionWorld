#include <VWPairing/Typing/FieldMirror.hpp>

#include <VWPairing/Typing/TextLimits.hpp>

#include <utility>

namespace vw::pairing {

void FieldMirror::hear(const std::optional<GlassesWord>& word) {
    if (word && std::holds_alternative<FieldWord>(*word)) {
        take(std::get<FieldWord>(*word));
        return;
    }
    if (word && std::holds_alternative<SaidWord>(*word)) {
        const auto& said = std::get<SaidWord>(*word);
        if (said.number == last_said_) {
            answer_ = said.answer;
        }
        return;
    }
    if (std::exchange(field_, std::nullopt)) {
        text_.clear();
        ++turns_;
    }
    const auto now = word ? std::get<NoFieldWord>(*word) : NoFieldWord{};
    is_in_world_ = now.is_in_world;
    may_speak_ = now.may_speak;
}

void FieldMirror::take(const FieldWord& word) {
    const bool is_new = !field_ || field_->state.field != word.state.field;
    const bool was_edited = is_new || field_->state.edits != word.state.edits;
    if (is_new) {
        is_known_ = false;
    }
    // Also when they tell for the first time what was in it already.
    if (was_edited || (word.text && !is_known_)) {
        text_ = word.text.value_or("");
        change_ = word.state.change;
        ++turns_;
    }
    is_known_ = word.is_empty || word.text || (is_known_ && !was_edited);
    field_ = word;
    // It stays here only as text_.
    field_->text.reset();
}

std::optional<PhoneWord> FieldMirror::open() const {
    return hides_text() ? std::optional<PhoneWord>{OpenWord{field_->state.field}} : std::nullopt;
}

std::optional<PhoneWord> FieldMirror::type(const std::string& text, std::uint32_t turns) {
    if (!field_ || hides_text() || turns != turns_ || text == text_ ||
        text.size() > TextLimits::kField) {
        return std::nullopt;
    }
    text_ = text;
    return TypeWord{{field_->state.field, field_->state.edits, ++change_}, text_};
}

std::vector<PhoneWord> FieldMirror::submit(const std::string& text, std::uint32_t turns) {
    std::vector<PhoneWord> words;
    if (auto typed = type(text, turns)) {
        words.push_back(std::move(*typed));
    }
    if (!field_ || hides_text() || field_->button == FieldButton::None || turns != turns_ ||
        text != text_) {
        return {};
    }
    words.emplace_back(SubmitWord{{field_->state.field, field_->state.edits, change_}});
    return words;
}

std::optional<PhoneWord> FieldMirror::say(const std::string& text) {
    if (field_ || !may_speak_ || text.empty() || text.size() > TextLimits::kSpeech) {
        return std::nullopt;
    }
    answer_.reset();
    return SayWord{++last_said_, text};
}

}  // namespace vw::pairing
