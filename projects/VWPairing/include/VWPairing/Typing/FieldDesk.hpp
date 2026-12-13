#pragma once

#include <VWPairing/Typing/GlassesWords.hpp>

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::pairing {

/// On the glasses: the text field that a page offers to the person's phones, and what the
/// phones may do with it. A phone that does not know what is in the field now gets told
/// instead of being obeyed.
class FieldDesk {
public:
    struct Offer {
        std::string label;
        FieldButton button = FieldButton::None;
        bool has_many_lines = false;
    };
    /// What the app has to do for a phone.
    struct Order {
        enum class Kind { Write, Press, Say } kind;
        /// For Write the whole text of the field, for Say what to say.
        std::string text;
        Bytes32 phone{};
        /// Goes back with the answer to Say.
        std::uint32_t number = 0;
    };
    using News = std::vector<std::pair<Bytes32, GlassesWord>>;

    /// Each field is a new one, also the same on the page when its text goes to others now.
    void open(Offer offer, std::string text);
    void close();
    /// The page says what is in the field, whoever wrote it.
    void holds(const std::string& text);

    /// Whether the app is in front of somebody who is in the world. Phones do nothing
    /// otherwise.
    void set_awake(bool is_awake);
    /// Whether the person lets their phones speak for them.
    void set_may_speak(bool may_speak);

    /// It has just connected.
    void arrive(const Bytes32& phone);
    [[nodiscard]] std::optional<Order> hear(const Bytes32& phone, const PhoneWord& word);

    /// What the phones have to be told since the last call.
    [[nodiscard]] News take_news();

private:
    struct Phone {
        /// Of the open field; see FieldState.
        std::uint32_t edits = 0;
        std::uint32_t change = 0;
        bool has_opened = false;
        bool is_behind = true;
    };
    struct Field {
        std::uint32_t number;
        Offer offer;
        std::string text;
    };

    [[nodiscard]] std::optional<Order> obey(const Bytes32& name, Phone& phone, const OpenWord& word);
    [[nodiscard]] std::optional<Order> obey(const Bytes32& name, Phone& phone, const TypeWord& word);
    [[nodiscard]] std::optional<Order> obey(const Bytes32& name, Phone& phone, const SubmitWord& word);
    [[nodiscard]] std::optional<Order> obey(const Bytes32& name, Phone& phone, const SayWord& word);

    [[nodiscard]] bool is_up_to_date(const Phone& phone, const FieldState& state) const;
    [[nodiscard]] GlassesWord word_for(const Phone& phone) const;
    void forget_openings_if_empty();
    void everybody_is_behind();

    std::optional<Field> field_;
    std::uint32_t last_number_ = 0;
    std::map<Bytes32, Phone> phones_;
    bool is_awake_ = false;
    bool may_speak_ = false;
    News answers_;
};

}  // namespace vw::pairing
