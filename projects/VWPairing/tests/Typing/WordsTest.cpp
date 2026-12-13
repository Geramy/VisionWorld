#include <VWPairing/Link/PairedConnection.hpp>
#include <VWPairing/Typing/GlassesWords.hpp>
#include <VWPairing/Typing/PhoneWords.hpp>
#include <VWPairing/Typing/TextLimits.hpp>

#include <gtest/gtest.h>

namespace vw::pairing {
namespace {

const FieldState kState{7, 0x01020304, 99};

TEST(WordsTest, ThePhonesWordsComeBack) {
    const auto type = read_phone_word(to_bytes(TypeWord{kState, "héllo"}));
    ASSERT_TRUE(type && std::holds_alternative<TypeWord>(*type));
    EXPECT_EQ(std::get<TypeWord>(*type).state, kState);
    EXPECT_EQ(std::get<TypeWord>(*type).text, "héllo");
    const auto submit = read_phone_word(to_bytes(SubmitWord{kState}));
    ASSERT_TRUE(submit && std::holds_alternative<SubmitWord>(*submit));
    EXPECT_EQ(std::get<SubmitWord>(*submit).state, kState);
    const auto open = read_phone_word(to_bytes(OpenWord{7}));
    ASSERT_TRUE(open && std::holds_alternative<OpenWord>(*open));
    EXPECT_EQ(std::get<OpenWord>(*open).field, 7U);
    const auto say = read_phone_word(to_bytes(SayWord{3, "hi"}));
    ASSERT_TRUE(say && std::holds_alternative<SayWord>(*say));
    EXPECT_EQ(std::get<SayWord>(*say).text, "hi");
}

TEST(WordsTest, TheGlassesWordsComeBack) {
    const FieldWord field{.state = kState,
                          .button = FieldButton::Send,
                          .has_many_lines = true,
                          .label = "Message",
                          .is_empty = false,
                          .text = "so far"};
    const auto read = read_glasses_word(to_bytes(field));
    ASSERT_TRUE(read && std::holds_alternative<FieldWord>(*read));
    const auto& back = std::get<FieldWord>(*read);
    EXPECT_EQ(back.state, kState);
    EXPECT_EQ(back.button, FieldButton::Send);
    EXPECT_TRUE(back.has_many_lines);
    EXPECT_FALSE(back.is_empty);
    EXPECT_EQ(back.label, "Message");
    EXPECT_EQ(back.text, "so far");
    const auto none = read_glasses_word(to_bytes(NoFieldWord{false, true}));
    ASSERT_TRUE(none && std::holds_alternative<NoFieldWord>(*none));
    EXPECT_TRUE(std::get<NoFieldWord>(*none).may_speak);
    EXPECT_FALSE(std::get<NoFieldWord>(*none).is_in_world);
    const auto said = read_glasses_word(to_bytes(SaidWord{3, SayAnswer::NotAllowed}));
    ASSERT_TRUE(said && std::holds_alternative<SaidWord>(*said));
    EXPECT_EQ(std::get<SaidWord>(*said).answer, SayAnswer::NotAllowed);
}

TEST(WordsTest, NobodySaysWhatIsForTheOtherSide) {
    EXPECT_FALSE(read_phone_word(to_bytes(NoFieldWord{})));
    EXPECT_FALSE(read_phone_word(to_bytes(SaidWord{})));
    EXPECT_FALSE(read_glasses_word(to_bytes(OpenWord{1})));
    EXPECT_FALSE(read_glasses_word(to_bytes(SayWord{1, "hi"})));
}

TEST(WordsTest, LengthsAreExact) {
    const std::vector<Bytes> phone{to_bytes(OpenWord{7}), to_bytes(SubmitWord{kState})};
    for (auto message : phone) {
        message.push_back(0);
        EXPECT_FALSE(read_phone_word(message));
        message.resize(message.size() - 2);
        EXPECT_FALSE(read_phone_word(message));
    }
    auto said = to_bytes(SaidWord{});
    said.push_back(0);
    EXPECT_FALSE(read_glasses_word(said));
    const Bytes type = to_bytes(TypeWord{kState, ""});
    EXPECT_FALSE(read_phone_word(View{type}.first(type.size() - 1)));
    EXPECT_FALSE(read_phone_word({}));
    EXPECT_FALSE(read_phone_word(Bytes{200}));
}

TEST(WordsTest, TheLongestMessageOfEachKindFits) {
    const std::string most(TextLimits::kField, 'x');
    const std::string label(TextLimits::kLabel, 'l');
    const auto type = to_bytes(TypeWord{kState, most});
    EXPECT_TRUE(read_phone_word(type));
    EXPECT_FALSE(read_phone_word(to_bytes(TypeWord{kState, most + "x"})));
    const auto say = to_bytes(SayWord{1, std::string(TextLimits::kSpeech, 'x')});
    EXPECT_TRUE(read_phone_word(say));
    EXPECT_FALSE(read_phone_word(to_bytes(SayWord{1, std::string(TextLimits::kSpeech + 1, 'x')})));
    const auto field = to_bytes(FieldWord{.state = kState, .label = label, .text = most});
    EXPECT_TRUE(read_glasses_word(field));
    EXPECT_EQ(field.size(), TextLimits::kMessage);
    EXPECT_LT(type.size(), TextLimits::kMessage);
}

TEST(WordsTest, MarksThatNobodyKnowsAreRefused) {
    auto field = to_bytes(FieldWord{.state = kState, .label = "Name"});
    ASSERT_TRUE(read_glasses_word(field));
    auto marks = field;
    marks[14] |= 0x80;
    EXPECT_FALSE(read_glasses_word(marks));
    auto button = field;
    button[13] = 9;
    EXPECT_FALSE(read_glasses_word(button));
    field.push_back('t');
    EXPECT_FALSE(read_glasses_word(field)) << "text that it says is not there";
}

}  // namespace
}  // namespace vw::pairing
