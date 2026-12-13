#include <VWPairing/Typing/FieldDesk.hpp>
#include <VWPairing/Typing/FieldMirror.hpp>
#include <VWPairing/Typing/TextLimits.hpp>

#include <gtest/gtest.h>

namespace vw::pairing {
namespace {

using Kind = FieldDesk::Order::Kind;

const Bytes32 kOne{1};
const Bytes32 kTwo{2};

/// The glasses and two phones, with the messages between them in the order in which they go.
class FieldTest : public testing::Test {
protected:
    void SetUp() override {
        desk_.set_awake(true);
        desk_.set_may_speak(true);
        desk_.arrive(kOne);
        desk_.arrive(kTwo);
        deliver();
    }

    void deliver() {
        for (const auto& [phone, word] : desk_.take_news()) {
            const auto read = read_glasses_word(to_bytes(word));
            ASSERT_TRUE(read);
            (phone == kOne ? one_ : two_).hear(read);
        }
    }
    std::optional<FieldDesk::Order> send(const std::optional<PhoneWord>& word, const Bytes32& from = kOne) {
        return word ? desk_.hear(from, *word) : std::nullopt;
    }
    std::optional<FieldDesk::Order> press(FieldMirror& phone) {
        const auto words = phone.submit(phone.text(), phone.turns());
        return words.empty() ? std::nullopt : send(words.back());
    }
    void open(std::string text = "", bool has_many_lines = false) {
        desk_.open({"Message", FieldButton::Send, has_many_lines}, std::move(text));
        deliver();
    }

    FieldDesk desk_;
    FieldMirror one_;
    FieldMirror two_;
};

TEST_F(FieldTest, WritesWhatThePhoneTypesAndPressesItsButton) {
    open();
    ASSERT_TRUE(one_.field());
    EXPECT_EQ(one_.field()->label, "Message");
    const auto written = send(one_.type("hello", one_.turns()));
    ASSERT_TRUE(written);
    EXPECT_EQ(written->kind, Kind::Write);
    EXPECT_EQ(written->text, "hello");
    const auto pressed = press(one_);
    ASSERT_TRUE(pressed);
    EXPECT_EQ(pressed->kind, Kind::Press);
    EXPECT_EQ(pressed->text, "hello");
}

TEST_F(FieldTest, FastTypingDoesNotWaitForTheGlasses) {
    open();
    const auto first = one_.type("h", one_.turns());
    const auto second = one_.type("he", one_.turns());
    const auto turns = one_.turns();
    EXPECT_TRUE(send(first));
    deliver();
    EXPECT_EQ(one_.text(), "he") << "an answer to what was typed before takes nothing back";
    EXPECT_EQ(one_.turns(), turns);
    EXPECT_EQ(send(second)->text, "he");
}

TEST_F(FieldTest, WhatIsInTheFieldStaysThereUntilAPhoneAsks) {
    open("a secret");
    EXPECT_TRUE(one_.hides_text());
    EXPECT_EQ(one_.text(), "");
    EXPECT_FALSE(one_.type("mine", one_.turns()));
    EXPECT_TRUE(one_.submit("", one_.turns()).empty());
    send(one_.open());
    deliver();
    EXPECT_EQ(one_.text(), "a secret");
    EXPECT_TRUE(two_.hides_text());
    EXPECT_EQ(two_.text(), "") << "only the one that asked";
    EXPECT_EQ(send(one_.type("a secret!", one_.turns()))->text, "a secret!");
}

TEST_F(FieldTest, APhoneThatDoesNotKnowTheTextIsNotObeyed) {
    open("a secret");
    const FieldState state = one_.field()->state;
    EXPECT_FALSE(send(TypeWord{{state.field, state.edits, 1}, "overwritten"}));
    EXPECT_FALSE(send(SubmitWord{state}));
}

TEST_F(FieldTest, SubmitsOnlyTheTextThatThePhoneShows) {
    open();
    send(one_.type("yes", one_.turns()));
    const auto submit = one_.submit(one_.text(), one_.turns()).back();
    desk_.holds("no");
    EXPECT_FALSE(send(submit)) << "somebody wrote on the glasses in between";
    EXPECT_FALSE(send(one_.type("yes!", one_.turns())));
    deliver();
    EXPECT_EQ(one_.text(), "no");
    EXPECT_EQ(press(one_)->text, "no");
}

TEST_F(FieldTest, TheLastLettersGoWithTheButton) {
    open();
    send(one_.type("hell", one_.turns()));
    const auto words = one_.submit("hello", one_.turns());
    ASSERT_EQ(words.size(), 2U);
    EXPECT_EQ(send(words[0])->text, "hello");
    EXPECT_EQ(send(words[1])->text, "hello");
    EXPECT_TRUE(one_.submit(std::string(TextLimits::kField + 1, 'x'), one_.turns()).empty())
        << "it never sends less than the phone shows";
}

TEST_F(FieldTest, WhatWasWrittenForOneFieldStaysOutOfTheNext) {
    open();
    const auto turns = one_.turns();
    open();
    EXPECT_FALSE(one_.type("for Ann", turns));
    EXPECT_TRUE(one_.submit("for Ann", turns).empty());
}

TEST_F(FieldTest, AfterAMessageTheNextDraftStaysOnTheGlasses) {
    open();
    send(one_.type("hello", one_.turns()));
    desk_.holds("");
    desk_.holds("a draft");
    deliver();
    EXPECT_TRUE(one_.hides_text());
    EXPECT_EQ(one_.text(), "");
    send(one_.open());
    deliver();
    EXPECT_EQ(one_.text(), "a draft");
    desk_.set_awake(false);
    deliver();
    desk_.set_awake(true);
    deliver();
    EXPECT_TRUE(one_.hides_text()) << "somebody else may wear the glasses now";
}

TEST_F(FieldTest, TwoPhonesDoNotWriteOverEachOther) {
    open();
    send(one_.type("one", one_.turns()));
    EXPECT_FALSE(send(two_.type("two", two_.turns()), kTwo));
    deliver();
    EXPECT_TRUE(two_.hides_text());
    send(two_.open(), kTwo);
    deliver();
    EXPECT_EQ(two_.text(), "one");
    EXPECT_EQ(send(two_.type("one two", two_.turns()), kTwo)->text, "one two");
    deliver();
    EXPECT_EQ(one_.text(), "one two");
}

TEST_F(FieldTest, ALateWordNeverLandsInTheNextField) {
    open();
    const auto typed = one_.type("for Ann", one_.turns());
    const auto submit = one_.submit(one_.text(), one_.turns()).back();
    open();
    EXPECT_FALSE(send(typed));
    EXPECT_FALSE(send(submit));
    desk_.close();
    EXPECT_FALSE(send(typed));
    deliver();
    EXPECT_FALSE(one_.field());
    EXPECT_EQ(one_.text(), "");
}

TEST_F(FieldTest, TypingNeverDoesWhatTheButtonDoes) {
    open();
    const auto written = send(one_.type("one\ntwo\x07", one_.turns()));
    ASSERT_TRUE(written);
    EXPECT_EQ(written->text, "one two");
    deliver();
    EXPECT_EQ(one_.text(), "one two") << "the phone shows what is there";
    EXPECT_EQ(press(one_)->text, "one two");
    open("", true);
    EXPECT_EQ(send(one_.type("one\ntwo", one_.turns()))->text, "one\ntwo");
}

TEST_F(FieldTest, NothingHappensWhileNobodyIsThere) {
    open();
    const auto typed = one_.type("hello", one_.turns());
    desk_.set_awake(false);
    EXPECT_FALSE(send(typed));
    EXPECT_FALSE(send(SayWord{1, "hello"}));
    deliver();
    EXPECT_FALSE(one_.field());
    EXPECT_FALSE(one_.may_speak());
    EXPECT_FALSE(one_.is_in_world());
    desk_.set_awake(true);
    deliver();
    EXPECT_TRUE(one_.is_in_world());
    EXPECT_TRUE(one_.field());
}

TEST_F(FieldTest, SpeaksOnlyWhenItMay) {
    const auto said = send(one_.say("  hello "));
    ASSERT_TRUE(said);
    EXPECT_EQ(said->kind, Kind::Say);
    EXPECT_EQ(said->text, "hello");
    EXPECT_EQ(said->number, 1U);
    desk_.set_may_speak(false);
    const auto late = one_.say("again");
    EXPECT_FALSE(send(late));
    deliver();
    EXPECT_EQ(one_.answer(), SayAnswer::NotAllowed);
    EXPECT_FALSE(one_.say("again"));
}

TEST_F(FieldTest, AnEndedConnectionLeavesNothingOnThePhone) {
    open("a draft");
    send(one_.open());
    deliver();
    one_.hear(std::nullopt);
    EXPECT_FALSE(one_.field());
    EXPECT_EQ(one_.text(), "");
    desk_.arrive(kOne);
    deliver();
    EXPECT_TRUE(one_.hides_text()) << "it has to ask again";
}

}  // namespace
}  // namespace vw::pairing
