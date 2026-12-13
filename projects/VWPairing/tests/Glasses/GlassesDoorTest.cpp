#include <VWPairing/Crypto/SystemCrypto.hpp>
#include <VWPairing/Glasses/GlassesDoor.hpp>
#include <VWPairing/Phone/PairingCall.hpp>
#include <VWPairing/Phone/PhoneLink.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <thread>

namespace vw::pairing {
namespace {

using namespace std::chrono_literals;

const SystemCrypto kCrypto;
using Call = PairingCall<SystemCrypto>;
using Typed = PhonePairing<SystemCrypto>::Typed;
using Asking = PhonePairing<SystemCrypto>::State;

/// Both ends on this machine, with a clock of their own.
class GlassesDoorTest : public testing::Test {
protected:
    net::SocketAddress address() const {
        return net::SocketAddress::from_ipv4(0x7F000001, door_.port());
    }

    std::unique_ptr<Call> call() {
        return Call::begin({kCrypto, limit_, DeviceKind::Phone}, address(), 1s, now_);
    }

    /// Lets both sides take in what is under way. Does not ask again after a yes, as some
    /// answers are given only once.
    template <typename Done>
    bool run_until(Call* call, Done done) {
        for (int i = 0; i < 400; ++i) {
            if (done()) {
                return true;
            }
            if (call != nullptr) {
                call->advance(now_);
            }
            door_.advance(now_);
            std::this_thread::sleep_for(1ms);
        }
        return done();
    }

    PairKeys pair_up() {
        door_.desk().open();
        auto phone = call();
        EXPECT_TRUE(run_until(phone.get(), [&] {
            return phone->pairing().state() == Asking::AskingForNumber && door_.desk().number();
        }));
        EXPECT_EQ(phone->type(*door_.desk().number(), now_), Typed::Right);
        run_until(phone.get(), [&, i = 0]() mutable { return ++i > 20; });
        const auto kept = door_.desk().answer(true, now_);
        EXPECT_TRUE(run_until(phone.get(), [&] { return phone->pairing().pair().has_value(); }));
        EXPECT_TRUE(kept && kept->keys == *phone->pairing().pair());
        door_.desk().close(now_);
        return kept->keys;
    }

    /// The glasses answer while the phone waits.
    std::optional<PairedConnection<SystemCrypto>> connect(const PairKeys& pair) {
        std::atomic<bool> is_over = false;
        std::thread glasses{[&] {
            while (!is_over) {
                door_.advance(now_);
                std::this_thread::sleep_for(1ms);
            }
        }};
        auto link = PhoneLink<SystemCrypto>::open(kCrypto, pair, address(), 1s);
        is_over = true;
        glasses.join();
        return link;
    }

    double now_ = 0.0;
    ExchangeLimit limit_;
    GlassesDoor<SystemCrypto> door_{kCrypto, net::SocketAddress::from_ipv4(0x7F000001, 0)};
};

TEST_F(GlassesDoorTest, PairsAndThenConnects) {
    const auto pair = pair_up();
    door_.set_pairs({pair});
    auto phone = connect(pair);
    ASSERT_TRUE(phone);
    EXPECT_TRUE(run_until(nullptr, [&] { return door_.is_connected(pair.name); }));
}

TEST_F(GlassesDoorTest, APhoneThatSpeaksForTheGlassesIsCutOff) {
    const auto pair = pair_up();
    door_.set_pairs({pair});
    auto phone = connect(pair);
    ASSERT_TRUE(phone);
    ASSERT_TRUE(run_until(nullptr, [&] { return door_.is_connected(pair.name); }));
    phone->say(to_bytes(SayWord{1, "hello"}));
    phone->say(to_bytes(NoFieldWord{}));
    phone->say(to_bytes(SayWord{2, "hello again"}));
    EXPECT_TRUE(run_until(nullptr, [&] { return !door_.is_connected(pair.name); }));
    EXPECT_EQ(door_.take_news().size(), 2U) << "that it came, and the first word";
}

TEST_F(GlassesDoorTest, NobodyPairsWhileThePageIsClosed) {
    auto phone = call();
    EXPECT_TRUE(run_until(phone.get(), [&] { return phone->pairing().state() == Asking::Over; }));
    EXPECT_FALSE(door_.desk().number());
}

TEST_F(GlassesDoorTest, AFourthTryNeedsThePageAgainOnBothSides) {
    door_.desk().open();
    for (int i = 0; i < ExchangeLimit::kMost; ++i) {
        auto phone = call();
        ASSERT_TRUE(run_until(phone.get(), [&] { return door_.desk().number().has_value(); }));
        static_cast<void>(door_.desk().answer(false, now_));
    }
    EXPECT_FALSE(door_.desk().is_open());
    EXPECT_FALSE(call()) << "the phone has its own limit";
    limit_.page_opened();
    auto phone = call();
    EXPECT_TRUE(run_until(phone.get(), [&] { return phone->pairing().state() == Asking::Over; }));
}

TEST_F(GlassesDoorTest, AStrangerDoesNotGetIn) {
    const auto pair = pair_up();
    door_.set_pairs({pair});
    auto other = pair;
    other.session = kCrypto.random();
    EXPECT_FALSE(connect(other));
    EXPECT_EQ(door_.connected(), 0U);
}

TEST_F(GlassesDoorTest, ARepeatedFirstMessageDoesNotTakeThePlaceOfThePhone) {
    const auto pair = pair_up();
    door_.set_pairs({pair});
    auto phone = connect(pair);
    ASSERT_TRUE(phone);
    ASSERT_TRUE(run_until(nullptr, [&] { return door_.is_connected(pair.name); }));

    Handshake<SystemCrypto> old{kCrypto, pair.session};
    auto thief = net::TcpConnection::open(address(), 1s);
    ASSERT_TRUE(thief && Frames::send(*thief, Knock::make(Knock::Purpose::Link, old.begin())));
    run_until(nullptr, [i = 0]() mutable { return ++i > 50; });
    EXPECT_TRUE(phone->is_open());
    phone->advance();
    EXPECT_TRUE(phone->is_open()) << "the glasses must not have let go of it";
    now_ += GlassesDoor<SystemCrypto>::kSecondsToKnock + 1.0;
    run_until(nullptr, [i = 0]() mutable { return ++i > 5; });
    EXPECT_EQ(door_.connected(), 1U);
}

TEST_F(GlassesDoorTest, RemovingOnTheGlassesEndsTheConnectionAtOnce) {
    const auto pair = pair_up();
    door_.set_pairs({pair});
    auto phone = connect(pair);
    ASSERT_TRUE(phone);
    ASSERT_TRUE(run_until(nullptr, [&] { return door_.is_connected(pair.name); }));
    door_.set_pairs({});
    EXPECT_EQ(door_.connected(), 0U);
    EXPECT_TRUE(run_until(nullptr, [&] {
        phone->advance();
        return phone->is_removed();
    }));
    EXPECT_FALSE(connect(pair));
}

TEST_F(GlassesDoorTest, RemovingOnThePhoneTellsTheGlasses) {
    const auto pair = pair_up();
    door_.set_pairs({pair});
    auto phone = connect(pair);
    ASSERT_TRUE(phone);
    phone->say(LinkWord::Removed);
    phone.reset();
    std::vector<Bytes32> removed;
    EXPECT_TRUE(run_until(nullptr, [&] {
        removed = door_.take_removed();
        return !removed.empty();
    }));
    EXPECT_EQ(removed, std::vector{pair.name});
}

TEST_F(GlassesDoorTest, WhoSaysTooMuchOrNothingHasToGo) {
    auto talker = net::TcpConnection::open(address(), 1s);
    ASSERT_TRUE(talker);
    ASSERT_TRUE(Frames::send(*talker, Bytes(Knock::kLongest + 1, 1)));
    auto silent = net::TcpConnection::open(address(), 1s);
    ASSERT_TRUE(silent);
    EXPECT_TRUE(run_until(nullptr, [&] { return !Frames::hear(*talker).is_open; }));
    EXPECT_TRUE(Frames::hear(*silent).is_open);
    now_ += GlassesDoor<SystemCrypto>::kSecondsToKnock;
    EXPECT_TRUE(run_until(nullptr, [&] { return !Frames::hear(*silent).is_open; }));
}

}  // namespace
}  // namespace vw::pairing
