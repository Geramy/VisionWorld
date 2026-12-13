#include <VWPairing/Typing/FieldDesk.hpp>

#include <VWPairing/Typing/TextLimits.hpp>
#include <VWShared/Text/PlainText.hpp>

namespace vw::pairing {

void FieldDesk::open(Offer offer, std::string text) {
    offer.label = PlainText::shortened(offer.label, PlainText::Lines::One, TextLimits::kLabel);
    field_ = {++last_number_, std::move(offer), std::move(text)};
    for (auto& [name, phone] : phones_) {
        phone = {};
    }
}

void FieldDesk::close() {
    if (field_) {
        field_.reset();
        everybody_is_behind();
    }
}

void FieldDesk::holds(const std::string& text) {
    if (!field_ || field_->text == text) {
        return;
    }
    field_->text = text;
    for (auto& [name, phone] : phones_) {
        ++phone.edits;
        phone.is_behind = true;
    }
    forget_openings_if_empty();
}

void FieldDesk::set_awake(bool is_awake) {
    if (std::exchange(is_awake_, is_awake) != is_awake) {
        everybody_is_behind();
        for (auto& [name, phone] : phones_) {
            phone.has_opened = false;
        }
    }
}

void FieldDesk::set_may_speak(bool may_speak) {
    if (std::exchange(may_speak_, may_speak) != may_speak) {
        everybody_is_behind();
    }
}

void FieldDesk::arrive(const Bytes32& phone) {
    phones_.insert_or_assign(phone, Phone{});
}

std::optional<FieldDesk::Order> FieldDesk::hear(const Bytes32& phone, const PhoneWord& word) {
    const auto found = phones_.find(phone);
    if (found == phones_.end()) {
        return std::nullopt;
    }
    return std::visit([&](const auto& said) { return obey(phone, found->second, said); }, word);
}

std::optional<FieldDesk::Order> FieldDesk::obey(const Bytes32& /*name*/, Phone& phone,
                                                const OpenWord& word) {
    phone.is_behind = true;
    phone.has_opened |= is_awake_ && field_ && field_->number == word.field;
    return std::nullopt;
}

std::optional<FieldDesk::Order> FieldDesk::obey(const Bytes32& name, Phone& phone,
                                                const TypeWord& word) {
    phone.is_behind = true;
    if (!is_up_to_date(phone, word.state) || word.state.change <= phone.change) {
        return std::nullopt;
    }
    const auto lines = field_->offer.has_many_lines ? PlainText::Lines::Many : PlainText::Lines::One;
    const auto text = PlainText::while_typing(word.text, lines, TextLimits::kField);
    if (!text) {
        return std::nullopt;
    }
    for (auto& [other, theirs] : phones_) {
        // It has to take what is left of its text, too.
        if (other != name || *text != word.text) {
            ++theirs.edits;
            theirs.is_behind = true;
        }
    }
    phone.change = word.state.change;
    phone.has_opened = true;
    field_->text = *text;
    forget_openings_if_empty();
    return Order{Order::Kind::Write, *text, name};
}

std::optional<FieldDesk::Order> FieldDesk::obey(const Bytes32& name, Phone& phone,
                                                const SubmitWord& word) {
    if (!is_up_to_date(phone, word.state) || word.state.change != phone.change ||
        field_->offer.button == FieldButton::None) {
        phone.is_behind = true;
        return std::nullopt;
    }
    return Order{Order::Kind::Press, field_->text, name};
}

std::optional<FieldDesk::Order> FieldDesk::obey(const Bytes32& name, Phone& /*phone*/,
                                                const SayWord& word) {
    const auto text = PlainText::shortened(word.text, PlainText::Lines::Many, TextLimits::kSpeech);
    if (!is_awake_ || !may_speak_ || text.empty()) {
        answers_.emplace_back(name, SaidWord{word.number, is_awake_ && !may_speak_
                                                              ? SayAnswer::NotAllowed
                                                              : SayAnswer::NotNow});
        return std::nullopt;
    }
    return Order{Order::Kind::Say, text, name, word.number};
}

/// A phone that has not seen the text in the field does not know it.
bool FieldDesk::is_up_to_date(const Phone& phone, const FieldState& state) const {
    return is_awake_ && field_ && state.field == field_->number && state.edits == phone.edits &&
           (phone.has_opened || field_->text.empty());
}

GlassesWord FieldDesk::word_for(const Phone& phone) const {
    if (!field_ || !is_awake_) {
        return NoFieldWord{is_awake_, is_awake_ && may_speak_};
    }
    const bool fits = field_->text.size() <= TextLimits::kField;
    return FieldWord{.state = {field_->number, phone.edits, phone.change},
                     .button = field_->offer.button,
                     .has_many_lines = field_->offer.has_many_lines,
                     .label = field_->offer.label,
                     .is_empty = field_->text.empty(),
                     .text = phone.has_opened && fits ? std::optional{field_->text} : std::nullopt};
}

/// What comes next is another text, such as the next message.
void FieldDesk::forget_openings_if_empty() {
    for (auto& [name, phone] : phones_) {
        phone.has_opened &= !field_->text.empty();
    }
}

void FieldDesk::everybody_is_behind() {
    for (auto& [name, phone] : phones_) {
        phone.is_behind = true;
    }
}

FieldDesk::News FieldDesk::take_news() {
    auto news = std::exchange(answers_, {});
    for (auto& [name, phone] : phones_) {
        if (std::exchange(phone.is_behind, false)) {
            news.emplace_back(name, word_for(phone));
        }
    }
    return news;
}

}  // namespace vw::pairing
