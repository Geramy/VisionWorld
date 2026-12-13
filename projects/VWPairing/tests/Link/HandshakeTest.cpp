#include "../Crypto/Hex.hpp"

#include <VWPairing/Crypto/SystemCrypto.hpp>
#include <VWPairing/Link/Handshake.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::pairing {
namespace {

const SystemCrypto kCrypto;

/// "cacophony" test vectors, Noise_NNpsk0_25519_ChaChaPoly_SHA256. The open key is the first
/// 32 bytes of each side's message.
TEST(HandshakeTest, SaysWhatThePublishedExampleSays) {
    const auto prologue = from_hex("4a6f686e2047616c74");
    const auto pair_key = key_from_hex("54686973206973206d7920417573747269616e20706572737065637469766521");
    const auto first = from_hex(
        "ca35def5ae56cec33dc2036731ab14896bc4c75dbb07a61f879f8e3afa4c7944"
        "79b962b8aff8485742ac32f905ba45369e2465fb59e138a93d67a0d1266b6a54");
    const auto second = from_hex(
        "95ebc60d2b1fa672c1f46a8aa265ef51bfe38e7ccb39ec5be34069f144808843"
        "d6062704d5a9c422a8e834423f8c1feada7e8d0d910a1a2cd030fb584221e3");
    NoiseHandshake<SystemCrypto> phone{
        kCrypto, pair_key, prologue,
        {key_from_hex("893e28b9dc6ca8d611ab664754b8ceb7bac5117349a4439a6b0569da977c464a"),
         bytes_at(first, 0)}};
    NoiseHandshake<SystemCrypto> glasses{
        kCrypto, pair_key, prologue,
        {key_from_hex("bbdb4cdbd309f1a1f2e1456967fe288cadd6f712d65dc7b7793d5e63da6b375b"),
         bytes_at(second, 0)}};

    const auto ludwig = from_hex("4c756477696720766f6e204d69736573");
    EXPECT_EQ(phone.write_first(ludwig), first);
    EXPECT_EQ(glasses.read_first(first), ludwig);
    const auto murray = from_hex("4d757272617920526f746862617264");
    EXPECT_EQ(glasses.write_second(murray), second);
    EXPECT_EQ(phone.read_second(second), murray);

    auto phone_link = phone.make_link(true);
    auto glasses_link = glasses.make_link(false);
    const auto hayek = from_hex("462e20412e20486179656b");
    const auto third = from_hex("e632c3763d7669067383433197a3baddf146e9e70ad4b4e9e59e0f");
    EXPECT_EQ(phone_link.seal(hayek), third);
    EXPECT_EQ(glasses_link.open(third), hayek);
    const auto menger = from_hex("4361726c204d656e676572");
    EXPECT_EQ(glasses_link.seal(menger), from_hex("64c6bee32ea91c8474bb4c21d7a700109ad45af77b29764ba5eb1e"));
}

class LinkTest : public testing::Test {
protected:
    using Link = SealedLink<SystemCrypto>;

    /// The glasses' and the phone's end.
    std::pair<Link, Link> connect() {
        Handshake<SystemCrypto> phone{kCrypto, key_};
        Handshake<SystemCrypto> glasses{kCrypto, key_};
        first_ = phone.begin();
        auto answer = glasses.answer(first_);
        auto link = phone.finish(answer->message);
        return {std::move(answer->link), std::move(*link)};
    }

    Bytes32 key_ = kCrypto.random();
    Bytes first_;
};

TEST_F(LinkTest, BothSidesUnderstandEachOther) {
    auto [glasses, phone] = connect();
    EXPECT_FALSE(glasses.has_heard());
    EXPECT_EQ(glasses.open(phone.seal(view_of("hello"))), join(view_of("hello")));
    EXPECT_TRUE(glasses.has_heard());
    EXPECT_EQ(phone.open(glasses.seal(view_of("yes"))), join(view_of("yes")));
}

TEST_F(LinkTest, NothingGoesInPlainText) {
    auto [glasses, phone] = connect();
    const auto text = view_of("the same words");
    const auto once = phone.seal(text);
    const auto again = phone.seal(text);
    EXPECT_TRUE(std::ranges::search(once, text).empty());
    EXPECT_TRUE(std::ranges::search(again, text).empty());
    EXPECT_NE(once, again) << "nobody sees that the same was said twice";
    EXPECT_TRUE(std::ranges::search(first_, key_).empty());
}

TEST_F(LinkTest, AnotherPairCannotConnect) {
    Handshake<SystemCrypto> phone{kCrypto, kCrypto.random()};
    Handshake<SystemCrypto> glasses{kCrypto, key_};
    EXPECT_FALSE(glasses.answer(phone.begin()));
}

TEST_F(LinkTest, ARepeatedFirstMessageNeverCountsAsThePhone) {
    auto [before, phone] = connect();
    Handshake<SystemCrypto> again{kCrypto, key_};
    auto answer = again.answer(first_);
    ASSERT_TRUE(answer) << "it cannot be told from a new one";
    EXPECT_FALSE(answer->link.open(phone.seal(view_of("hello"))));
    EXPECT_FALSE(answer->link.has_heard());
}

TEST_F(LinkTest, RefusesAMessageThatCarriesSomething) {
    NoiseHandshake<SystemCrypto> phone{kCrypto, key_, view_of("Vision World link 1"), kCrypto.make_keys()};
    Handshake<SystemCrypto> glasses{kCrypto, key_};
    EXPECT_FALSE(glasses.answer(phone.write_first(view_of("now"))));
}

TEST_F(LinkTest, SwappedRepeatedAndMissingMessagesEndIt) {
    for (const auto order : {std::array{1, 0}, std::array{0, 0}, std::array{0, 2}}) {
        auto [glasses, phone] = connect();
        const std::array sealed{phone.seal(view_of("0")), phone.seal(view_of("1")), phone.seal(view_of("2"))};
        const bool is_first_right = glasses.open(sealed[static_cast<std::size_t>(order[0])]).has_value();
        EXPECT_EQ(is_first_right, order[0] == 0);
        EXPECT_FALSE(glasses.open(sealed[static_cast<std::size_t>(order[1])]));
        EXPECT_FALSE(glasses.open(sealed[1])) << "nothing opens any more";
    }
}

}  // namespace
}  // namespace vw::pairing
