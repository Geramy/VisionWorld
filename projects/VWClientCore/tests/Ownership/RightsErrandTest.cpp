#include <VWClientCore/Ownership/RightsErrand.hpp>

#include "../World/Cities.hpp"

#include <VWClientCore/Ownership/LandWords.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <utility>
#include <vector>

namespace vw::client {
namespace {

using land::Action;

constexpr AreaId kLand{5};
constexpr PersonId kAnn{2};
const RightsLink::Place kPlace{.area = kLand, .city = "Riverside"};

class RightsErrandTest : public testing::Test {
protected:
    static constexpr PeerId kServer{1000};
    static constexpr PeerId kPlayer{1};

    RightsErrandTest() {
        server_.send(kPlayer, packets::VWWelcomePacket{
                                  PlayerId{5}, 30, kCities.place(0, 0, {512, 0, 512}), PersonId{1}});
        pass();
    }

    void pass() {
        static_cast<void>(visit_.receive());
        visit_.run(errand_);
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                using Packet = std::decay_t<decltype(packet)>;
                if constexpr (std::is_same_v<Packet, packets::VWLandAccessQuestionPacket>) {
                    questions_.push_back(packet.request());
                }
                if constexpr (std::is_same_v<Packet, packets::VWLandRequestPacket>) {
                    changes_.push_back(packet);
                }
            });
        });
    }
    /// How the land is, as an answer to the last question.
    void say(land::LandAccess access) {
        ASSERT_FALSE(questions_.empty());
        server_.send(kPlayer, packets::VWLandAccessPacket{questions_.back(), std::move(access)});
        questions_.clear();
        pass();
    }
    void agree() {
        for (const auto& change : std::exchange(changes_, {})) {
            server_.send(kPlayer, packets::VWLandAnswerPacket::done(change.request(), 0));
        }
        pass();
    }

    const land::LandAccess open_{
        .area = kLand, .given = {{land::Everyone{}, {{Action::Enter}, {}}, ""}}, .bans = {}};
    const land::GiveRight let_ann_in_{kLand, kAnn, {{Action::Enter}, {}}};

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport transport_ = network_.attach(kPlayer);
    std::uint32_t visits_ = 0;
    WorldVisit<net::LoopbackTransport> visit_{transport_, kServer, visits_, "Ada"};
    RightsLink link_;
    RightsErrand errand_{link_};
    std::vector<std::uint32_t> questions_;
    std::vector<packets::VWLandRequestPacket> changes_;
};

TEST_F(RightsErrandTest, ClosesLandAndSaysSoOnce) {
    link_.let_in({kLand, Visitors::Nobody});
    pass();
    EXPECT_TRUE(changes_.empty()) << "first it must know how it is";
    say(open_);
    ASSERT_EQ(changes_.size(), 1U);
    EXPECT_EQ(changes_[0].deed(), land::LandRequest(land::GiveRight{kLand, land::Everyone{}, {}}));
    EXPECT_EQ(link_.take_notice(), "");
    agree();
    EXPECT_EQ(link_.take_notice(), in_words(Visitors::Nobody));
    EXPECT_EQ(link_.take_notice(), "");
    EXPECT_TRUE(questions_.empty()) << "no page is about it";
}

TEST_F(RightsErrandTest, SaysWhyLandStaysOpen) {
    link_.let_in({kLand, Visitors::Friends});
    pass();
    say(open_);
    ASSERT_EQ(changes_.size(), 2U);
    server_.send(kPlayer, packets::VWLandAnswerPacket::refused(changes_[0].request(),
                                                               land::Refusal::NotYours));
    server_.send(kPlayer, packets::VWLandAnswerPacket::done(changes_[1].request(), 0));
    pass();
    EXPECT_EQ(link_.take_notice(), in_words(land::Refusal::NotYours));
    EXPECT_EQ(link_.take_problem(), "");
}

TEST_F(RightsErrandTest, ThePageShowsAChangeAtOnceAndThenTheTruth) {
    link_.look_at(kPlace);
    EXPECT_FALSE(link_.view()->access);
    pass();
    say(open_);
    ASSERT_TRUE(link_.view()->access);
    EXPECT_EQ(link_.view()->access, open_);

    link_.give(let_ann_in_, "Ann");
    ASSERT_EQ(link_.view()->access->given.size(), 2U);
    EXPECT_EQ(link_.view()->access->given[1].name, "Ann");
    pass();
    ASSERT_EQ(changes_.size(), 1U);
    server_.send(kPlayer, packets::VWLandAnswerPacket::refused(changes_[0].request(),
                                                               land::Refusal::TooOften));
    pass();
    EXPECT_EQ(link_.take_problem(), in_words(land::Refusal::TooOften));
    EXPECT_EQ(link_.take_notice(), "");
    say(open_);
    EXPECT_EQ(link_.view()->access, open_);
}

TEST_F(RightsErrandTest, AnAnswerFromBeforeAChangeDoesNotUndoIt) {
    link_.look_at(kPlace);
    pass();
    const auto question = questions_.back();
    questions_.clear();
    // `give` needs to know how it is, which the page does once it was told.
    link_.show(open_);
    link_.give(let_ann_in_, "Ann");
    server_.send(kPlayer, packets::VWLandAccessPacket{question, open_});
    pass();
    EXPECT_EQ(link_.view()->access->given.size(), 2U);
}

TEST_F(RightsErrandTest, OtherLandIsNotMixedIn) {
    link_.look_at(kPlace);
    pass();
    link_.look_at({.area = AreaId{6}, .city = "Hillside"});
    say(open_);
    EXPECT_FALSE(link_.view()->access);
}

TEST_F(RightsErrandTest, ANewConnectionLooksAgain) {
    link_.look_at(kPlace);
    pass();
    say(open_);
    RightsErrand next{link_};
    visit_.run(next);
    pass();
    EXPECT_EQ(questions_.size(), 1U);
}

}  // namespace
}  // namespace vw::client
