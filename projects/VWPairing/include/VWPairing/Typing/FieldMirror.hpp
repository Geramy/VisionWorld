#pragma once

#include <VWPairing/Typing/GlassesWords.hpp>

#include <optional>
#include <string>
#include <vector>

namespace vw::pairing {

/// On the phone: what it knows of the field that is open on the glasses, and what the person
/// wrote into it here. It is gone when the field closes or the connection ends.
class FieldMirror {
public:
    /// Nothing when the connection has ended.
    void hear(const std::optional<GlassesWord>& word);

    /// Empty while no field is open.
    [[nodiscard]] const std::optional<FieldWord>& field() const { return field_; }
    [[nodiscard]] const std::string& text() const { return text_; }
    /// Grows whenever the text has become another one that the person did not write here.
    [[nodiscard]] std::uint32_t turns() const { return turns_; }
    /// There is text in the field that the glasses keep until the person asks for it.
    [[nodiscard]] bool hides_text() const { return field_ && !field_->is_empty && !is_known_; }
    /// Somebody is in the world with the glasses.
    [[nodiscard]] bool is_in_world() const { return field_ || is_in_world_; }
    [[nodiscard]] bool may_speak() const { return may_speak_; }
    /// The answer to the last thing that was said.
    [[nodiscard]] std::optional<SayAnswer> answer() const { return answer_; }

    /// All of these are for the glasses. Nothing when there is no field or nothing new, or
    /// when `turns` says that the person wrote it for what was in the field before.
    [[nodiscard]] std::optional<PhoneWord> open() const;
    [[nodiscard]] std::optional<PhoneWord> type(const std::string& text, std::uint32_t turns);
    /// With the last letters, if the glasses do not have them yet.
    [[nodiscard]] std::vector<PhoneWord> submit(const std::string& text, std::uint32_t turns);
    [[nodiscard]] std::optional<PhoneWord> say(const std::string& text);

private:
    void take(const FieldWord& word);

    std::optional<FieldWord> field_;
    std::string text_;
    bool is_known_ = false;
    std::uint32_t change_ = 0;
    std::uint32_t turns_ = 0;
    bool is_in_world_ = false;
    bool may_speak_ = false;
    std::uint32_t last_said_ = 0;
    std::optional<SayAnswer> answer_;
};

}  // namespace vw::pairing
