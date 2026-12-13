#include <VWPairing/Crypto/SystemCrypto.hpp>
#include <VWPairing/Exchange/GlassesPairing.hpp>
#include <VWPairing/Exchange/PhonePairing.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

namespace vw::pairing {
namespace {

const SystemCrypto kCrypto;
using Phone = PhonePairing<SystemCrypto>;
using Glasses = GlassesPairing<SystemCrypto>;

class ExchangeTest : public testing::Test {
protected:
    Phone make_phone() { return {kCrypto, DeviceKind::Phone, 0.0}; }
    Glasses make_glasses() { return {kCrypto, limit_, 0.0}; }

    /// Until the glasses show a number and the phone asks for one.
    static void compare(Phone& phone, Glasses& glasses) {
        const auto promise = glasses.hear(phone.begin(), 1.0);
        const auto nonce = phone.hear(*promise, 1.0);
        static_cast<void>(phone.hear(*glasses.hear(*nonce, 1.0), 1.0));
    }
    static std::optional<Bytes> type(Phone& phone, std::uint32_t number) {
        Bytes proof;
        return phone.type(number, proof, 2.0) == Phone::Typed::Right ? std::optional{proof} : std::nullopt;
    }

    ExchangeLimit limit_;
};

TEST_F(ExchangeTest, BothKeepTheSamePair) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    compare(phone, glasses);
    ASSERT_EQ(glasses.state(), Glasses::State::ShowingNumber);
    EXPECT_LT(glasses.number(), 1'000'000U);
    const auto proof = type(phone, glasses.number());
    ASSERT_TRUE(proof);
    EXPECT_FALSE(phone.pair()) << "not before the glasses agree";
    EXPECT_FALSE(glasses.hear(*proof, 2.0));
    EXPECT_FALSE(glasses.pair()) << "not before the person says yes";
    const auto yes = glasses.answer(true, 3.0);
    ASSERT_TRUE(yes);
    static_cast<void>(phone.hear(*yes, 3.0));
    ASSERT_TRUE(phone.pair() && glasses.pair());
    EXPECT_EQ(*phone.pair(), *glasses.pair());
    EXPECT_NE(phone.pair()->session, phone.pair()->hint);
    EXPECT_NE(phone.pair()->name, phone.pair()->hint);
}

TEST_F(ExchangeTest, WhoRecordsItLearnsNeitherTheNumberNorTheKeys) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    const auto hello = phone.begin();
    const auto promise = glasses.hear(hello, 1.0);
    const auto phone_nonce = phone.hear(*promise, 1.0);
    const auto glasses_nonce = glasses.hear(*phone_nonce, 1.0);
    static_cast<void>(phone.hear(*glasses_nonce, 1.0));
    const auto number = glasses.number();
    const auto proof = type(phone, number);
    ASSERT_TRUE(proof);
    static_cast<void>(glasses.hear(*proof, 2.0));
    const auto yes = glasses.answer(true, 3.0);
    ASSERT_TRUE(yes);

    const auto recorded = join(hello, *promise, *phone_nonce, *glasses_nonce, *proof, *yes);
    const auto holds = [&](View part) { return !std::ranges::search(recorded, part).empty(); };
    ASSERT_TRUE(holds(*proof));
    std::array<std::uint8_t, 4> bytes{};
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        bytes[i] = static_cast<std::uint8_t>(number >> (8 * i));
    }
    EXPECT_FALSE(holds(bytes));
    std::ranges::reverse(bytes);
    EXPECT_FALSE(holds(bytes));
    const auto digits = std::to_string(1'000'000 + number).substr(1);
    EXPECT_FALSE(holds(view_of(digits)));
    const auto pair = *glasses.pair();
    EXPECT_FALSE(holds(pair.session) || holds(pair.hint) || holds(pair.name));
}

TEST_F(ExchangeTest, SomebodyInTheMiddleHasTwoDifferentNumbers) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    ExchangeLimit other_limit;
    Glasses false_glasses{kCrypto, other_limit, 0.0};
    auto false_phone = make_phone();
    compare(phone, false_glasses);
    compare(false_phone, glasses);
    ASSERT_NE(false_glasses.number(), glasses.number());
    EXPECT_FALSE(type(phone, glasses.number()));
}

TEST_F(ExchangeTest, AStrangerWhoProvesTheNumberStillNeedsTheYes) {
    auto stranger = make_phone();
    auto glasses = make_glasses();
    compare(stranger, glasses);
    static_cast<void>(glasses.hear(*type(stranger, glasses.number()), 2.0));
    EXPECT_FALSE(glasses.answer(false, 3.0));
    EXPECT_EQ(glasses.end(), ExchangeEnd::Declined);
    EXPECT_FALSE(glasses.pair());
}

TEST_F(ExchangeTest, YesWithoutTheProofPairsNobody) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    compare(phone, glasses);
    EXPECT_FALSE(glasses.answer(true, 3.0));
    EXPECT_FALSE(glasses.pair());
}

TEST_F(ExchangeTest, ThreeWrongNumbersEndIt) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    compare(phone, glasses);
    const auto wrong = (glasses.number() + 1) % 1'000'000;
    Bytes proof;
    EXPECT_EQ(phone.type(wrong, proof, 2.0), Phone::Typed::Wrong);
    EXPECT_EQ(phone.type(wrong, proof, 2.0), Phone::Typed::Wrong);
    EXPECT_EQ(phone.type(wrong, proof, 2.0), Phone::Typed::Over);
    EXPECT_EQ(phone.type(glasses.number(), proof, 2.0), Phone::Typed::Over);
    EXPECT_TRUE(proof.empty());
}

TEST_F(ExchangeTest, APromiseThatWasNotKeptEndsIt) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    const auto nonce = phone.hear(*glasses.hear(phone.begin(), 1.0), 1.0);
    auto answer = *glasses.hear(*nonce, 1.0);
    answer.back() ^= 1;
    static_cast<void>(phone.hear(answer, 1.0));
    EXPECT_EQ(phone.end(), ExchangeEnd::Meddled);
}

TEST_F(ExchangeTest, ChangedOpenKeysGiveAnotherNumberOrNone) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    auto begin = phone.begin();
    begin[10] ^= 1;
    const auto nonce = phone.hear(*glasses.hear(begin, 1.0), 1.0);
    static_cast<void>(phone.hear(*glasses.hear(*nonce, 1.0), 1.0));
    EXPECT_EQ(phone.end(), ExchangeEnd::Meddled) << "the promise names both keys";
}

TEST_F(ExchangeTest, LengthsAreExact) {
    for (const int more : {-1, 1}) {
        auto phone = make_phone();
        auto glasses = make_glasses();
        auto nonce = *phone.hear(*glasses.hear(phone.begin(), 1.0), 1.0);
        nonce.resize(nonce.size() + static_cast<std::size_t>(more));
        EXPECT_FALSE(glasses.hear(nonce, 1.0));
        EXPECT_EQ(glasses.end(), ExchangeEnd::Meddled);

        auto other = make_glasses();
        auto again = make_phone();
        auto answer = *other.hear(*again.hear(*other.hear(again.begin(), 1.0), 1.0), 1.0);
        answer.resize(answer.size() + static_cast<std::size_t>(more));
        static_cast<void>(again.hear(answer, 1.0));
        EXPECT_EQ(again.end(), ExchangeEnd::Meddled);
    }
}

TEST_F(ExchangeTest, NobodyPairsWithTheirOwnKey) {
    auto phone = make_phone();
    const auto begin = phone.begin();
    const auto mirrored = ExchangeMessage::make(ExchangeStep::GlassesPromise, View{begin}.subspan(3), Bytes32{});
    EXPECT_FALSE(phone.hear(mirrored, 1.0));
    EXPECT_EQ(phone.end(), ExchangeEnd::Meddled);
}

TEST_F(ExchangeTest, AKeyThatEverybodyKnowsIsRefused) {
    auto glasses = make_glasses();
    const std::array<std::uint8_t, 2> who{Transcript::kVersion, 1};
    EXPECT_TRUE(glasses.hear(ExchangeMessage::make(ExchangeStep::PhoneBegins, who, Bytes32{}), 1.0));
    EXPECT_FALSE(glasses.hear(ExchangeMessage::make(ExchangeStep::PhoneNonce, kCrypto.random()), 1.0));
    EXPECT_EQ(glasses.end(), ExchangeEnd::Meddled);
}

TEST_F(ExchangeTest, OnlyPhonesTabletsAndComputersPair) {
    for (const std::uint8_t kind : std::array<std::uint8_t, 3>{0, 4, 16}) {
        auto glasses = make_glasses();
        const std::array<std::uint8_t, 2> who{Transcript::kVersion, kind};
        EXPECT_FALSE(glasses.hear(ExchangeMessage::make(ExchangeStep::PhoneBegins, who, kCrypto.random()), 1.0));
    }
}

TEST_F(ExchangeTest, TheFourthExchangeNeedsThePageOpenedAgain) {
    for (int i = 0; i < ExchangeLimit::kMost; ++i) {
        auto phone = make_phone();
        auto glasses = make_glasses();
        compare(phone, glasses);
        EXPECT_EQ(glasses.state(), Glasses::State::ShowingNumber);
    }
    auto fourth = make_glasses();
    EXPECT_FALSE(fourth.hear(make_phone().begin(), 1.0));
    limit_.page_opened();
    auto fifth = make_glasses();
    EXPECT_TRUE(fifth.hear(make_phone().begin(), 1.0));
}

TEST_F(ExchangeTest, TwoMinutesAreEnough) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    compare(phone, glasses);
    const auto proof = type(phone, glasses.number());
    static_cast<void>(glasses.hear(*proof, 2.0));
    EXPECT_FALSE(glasses.answer(true, kExchangeSeconds));
    EXPECT_EQ(glasses.end(), ExchangeEnd::TooLate);
    EXPECT_TRUE(phone.is_over(kExchangeSeconds));
}

TEST_F(ExchangeTest, AnythingOutOfTurnEndsIt) {
    auto phone = make_phone();
    auto glasses = make_glasses();
    compare(phone, glasses);
    EXPECT_FALSE(glasses.hear(phone.begin(), 2.0));
    EXPECT_EQ(glasses.end(), ExchangeEnd::Meddled);
    static_cast<void>(phone.hear(phone.begin(), 2.0));
    EXPECT_EQ(phone.end(), ExchangeEnd::Meddled);
}

}  // namespace
}  // namespace vw::pairing
