#include "../World/Cities.hpp"

#include <VWClientCore/Look/LookErrand.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PeerId kHeadset{1};
constexpr PlayerId kAnn{5};

LookLink::Look look_of(const char* person) {
    avatar::AvatarLook look;
    EXPECT_TRUE(look.set_person(person));
    return std::make_shared<const avatar::AvatarLook>(std::move(look));
}

LookLink::Look painted(const char* person) {
    auto look = *look_of(person);
    look.set_painted_skin(Sha256::of({}));
    return std::make_shared<const avatar::AvatarLook>(std::move(look));
}

class LookErrandTest : public testing::Test {
protected:
    void pass() {
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                if constexpr (std::is_same_v<decltype(packet), const packets::VWLookRequestPacket&>) {
                    asked_.push_back(packet);
                }
            });
        });
        static_cast<void>(visit_.receive());
        visit_.run(errand_);
    }
    void enter(PersonId person = PersonId{1}) {
        server_.send(kHeadset, packets::VWWelcomePacket{
                                   kAnn, 30, kCities.place(0, 0, {512, 0, 512}), person});
        pass();
    }
    void server_says(const LookLink::Look& look) {
        server_.send(kHeadset, packets::VWPlayerLookPacket{kAnn, look});
        pass();
        pass();
    }
    void answer(const std::optional<land::Refusal>& refusal = {}) {
        const auto request = asked_.back().request();
        server_.send(kHeadset, refusal ? packets::VWLandAnswerPacket::refused(request, *refusal)
                                       : packets::VWLandAnswerPacket::done(request, 0));
        pass();
    }

    void settle_skin(files::FileState state) {
        ASSERT_TRUE(files_->next_to_send());
        files_->note(files_->next_to_send()->hash, {.sent = 0, .end = state});
        pass();
        pass();
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport client_ = network_.attach(kHeadset);
    std::uint32_t visits_ = 0;
    WorldVisit<net::LoopbackTransport> visit_{client_, kServer, visits_, "Ann"};
    LookLink link_;
    std::shared_ptr<FileLink> files_ = std::make_shared<FileLink>();
    SkinUpload skins_{files_, [](const Sha256::Digest& skin) {
                          return std::vector{FileLink::Sending{skin, files::FileKind::Skin, std::make_shared<const ByteBuffer>()}};
                      }};
    LookErrand errand_{link_, skins_};
    std::vector<packets::VWLookRequestPacket> asked_;
};

TEST_F(LookErrandTest, BringsWhatTheServerRemembers) {
    enter();
    EXPECT_EQ(link_.reach(), LookReach::OnlyHere);
    server_says(look_of("emi"));
    ASSERT_NE(link_.own(), nullptr);
    EXPECT_EQ(*link_.own(), *look_of("emi"));
    EXPECT_EQ(link_.reach(), LookReach::Everyone);
    EXPECT_TRUE(asked_.empty());
}

TEST_F(LookErrandTest, OthersHearOfAPaintedSkinWhenTheWorldHasIt) {
    link_.save(painted("ben"));
    enter();
    server_says(nullptr);
    EXPECT_TRUE(asked_.empty());
    settle_skin(files::FileState::Kept);
    ASSERT_EQ(asked_.size(), 1U);
    EXPECT_EQ(asked_[0].deed().look, *painted("ben"));
    answer();
    server_says(painted("ben"));
    EXPECT_EQ(link_.reach(), LookReach::Everyone);
    EXPECT_EQ(*link_.own(), *painted("ben"));

    // The world has it now.
    link_.save(painted("emi"));
    pass();
    pass();
    ASSERT_EQ(asked_.size(), 2U);
    EXPECT_FALSE(files_->next_to_send());
}

TEST_F(LookErrandTest, TheRestOfALookGoesOnWithoutARefusedSkin) {
    link_.save(painted("ben"));
    enter();
    server_says(nullptr);
    settle_skin(files::FileState::TakenAway);
    ASSERT_EQ(asked_.size(), 1U);
    EXPECT_EQ(asked_[0].deed().look, *look_of("ben"));
    answer();
    server_says(look_of("ben"));
    EXPECT_EQ(link_.reach(), LookReach::WithoutSkin);
    EXPECT_EQ(*link_.own(), *look_of("ben"));
}

TEST_F(LookErrandTest, AsksOnceForWhatWasSavedBeforeTheVisit) {
    link_.save(look_of("ben"));
    enter();
    server_says(look_of("emi"));
    pass();
    ASSERT_EQ(asked_.size(), 1U);
    EXPECT_EQ(asked_[0].deed().look, *look_of("ben"));
    EXPECT_EQ(*link_.own(), *look_of("ben")) << "the newer one counts";
    answer();
    EXPECT_EQ(link_.reach(), LookReach::Everyone);
    EXPECT_FALSE(link_.wish());
}

TEST_F(LookErrandTest, TellsTheServerWhatOnlyTheHeadsetKnows) {
    LookLink kept{{look_of("dora")}};
    LookErrand errand{kept, skins_};
    enter();
    server_.send(kHeadset, packets::VWPlayerLookPacket{kAnn, nullptr});
    static_cast<void>(visit_.receive());
    visit_.run(errand);
    pass();
    ASSERT_EQ(asked_.size(), 1U);
    EXPECT_EQ(asked_[0].deed().look, *look_of("dora"));
}

TEST_F(LookErrandTest, WhatWasSavedWithoutAConnectionOutlivesTheApp) {
    KeptLook device;
    const auto keep = [&device](const KeptLook& kept) { device = kept; };
    LookLink{{look_of("emi")}, keep}.save(look_of("dora"));
    ASSERT_TRUE(device.waits);

    LookLink next_start{device, keep};
    LookErrand errand{next_start, skins_};
    const auto turn = [&] {
        static_cast<void>(visit_.receive());
        visit_.run(errand);
    };
    enter();
    server_.send(kHeadset, packets::VWPlayerLookPacket{kAnn, look_of("emi")});
    turn();
    pass();
    ASSERT_EQ(asked_.size(), 1U);
    EXPECT_EQ(asked_[0].deed().look, *look_of("dora"));
    EXPECT_TRUE(device.waits);

    server_.send(kHeadset, packets::VWLandAnswerPacket::done(asked_[0].request(), 0));
    turn();
    EXPECT_FALSE(device.waits);
    EXPECT_EQ(*device.look, *look_of("dora"));
}

TEST_F(LookErrandTest, WhatAnotherDeviceSavedIsRememberedHere) {
    KeptLook device;
    LookLink link{{look_of("emi")}, [&device](const KeptLook& kept) { device = kept; }};
    link.hear(look_of("ben"));
    ASSERT_NE(device.look, nullptr);
    EXPECT_EQ(*device.look, *look_of("ben"));
    EXPECT_FALSE(device.waits);
}

TEST_F(LookErrandTest, AnAnswerToAnOlderLookSaysNothingAboutANewerOne) {
    enter();
    server_says(nullptr);
    link_.save(look_of("ada"));
    pass();
    pass();
    ASSERT_EQ(asked_.size(), 1U);
    link_.save(look_of("ben"));
    answer();
    EXPECT_EQ(link_.reach(), LookReach::OnlyHere);
    pass();
    ASSERT_EQ(asked_.size(), 2U);
    answer(land::Refusal::NoSuchItem);
    EXPECT_EQ(link_.reach(), LookReach::Refused);
}

TEST_F(LookErrandTest, GuestsKeepTheirLookToThemselves) {
    link_.save(look_of("ada"));
    enter(PersonId{});
    pass();
    EXPECT_TRUE(asked_.empty());
    EXPECT_EQ(link_.reach(), LookReach::Guest);
    EXPECT_TRUE(link_.wish()) << "for when they have an account";
}

}  // namespace
}  // namespace vw::client
