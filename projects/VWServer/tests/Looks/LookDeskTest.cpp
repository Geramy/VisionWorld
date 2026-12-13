#include "../Ownership/LandTown.hpp"

#include <VWLand/Mail/MemoryMailStore.hpp>
#include <VWServer/Community/CommunityDesk.hpp>

namespace vw::server {
namespace {

class LookDeskTest : public LandTown {
protected:
    void SetUp() override {
        LandTown::SetUp();
        community_.emplace(*desk_, std::make_shared<land::MemoryMailStore>(), WorldRules{});
        ASSERT_TRUE(enter(kAnn));
        ASSERT_TRUE(enter(kBob));
    }

    std::optional<land::Refusal> wear(PeerId peer, const avatar::AvatarLook& look) {
        const auto request = ++requests_;
        community_->hear(transport_, *sessions_.find(peer),
                         packets::VWLookRequestPacket{request, {look}}, sessions_, ground_, now_);
        community_->step(transport_, sessions_, step(), now_);
        return heard(peer).answers.at(request).refusal();
    }

    static avatar::AvatarLook look_of(const char* person) {
        avatar::AvatarLook look;
        EXPECT_TRUE(look.set_person(person));
        return look;
    }

    std::optional<CommunityDesk<land::MemoryLandStore, land::MemoryMailStore>> community_;

private:
    std::uint32_t requests_ = 0;
};

TEST_F(LookDeskTest, WhoeverChoseLooksLikeThatAtOnceAndWhenTheyComeBack) {
    EXPECT_EQ(sessions_.find(kAnn)->look(), nullptr);
    EXPECT_EQ(wear(kAnn, look_of("gita")), std::nullopt);
    ASSERT_NE(sessions_.find(kAnn)->look(), nullptr);
    EXPECT_EQ(*sessions_.find(kAnn)->look(), look_of("gita"));
    ASSERT_NE(heard(kAnn).own_look, nullptr);
    EXPECT_EQ(*heard(kAnn).own_look, look_of("gita"));
    EXPECT_EQ(sessions_.find(kBob)->look(), nullptr);

    auto& bob = *sessions_.find(kBob);
    bob.set_person(sessions_.find(kAnn)->person());
    community_->arrived(transport_, bob);
    EXPECT_EQ(*bob.look(), look_of("gita"));
}

TEST_F(LookDeskTest, WhatIsRefusedChangesNothing) {
    EXPECT_EQ(wear(kAnn, look_of("gita")), std::nullopt);
    auto look = look_of("ada");
    look.wear(avatar::Skeleton::kSlots.id_at(2), {.id = avatar::LookItemId{1}});
    EXPECT_EQ(wear(kAnn, look), land::Refusal::NoSuchItem);
    EXPECT_EQ(*sessions_.find(kAnn)->look(), look_of("gita"));
}

TEST_F(LookDeskTest, APaintedSkinIsShownWhileItMayBeSeen) {
    auto look = look_of("gita");
    const auto skin = Sha256::of({});
    look.set_painted_skin(skin);
    EXPECT_EQ(wear(kAnn, look), land::Refusal::NoSuchItem);
    const auto person = sessions_.find(kAnn)->person();
    const things::ModelFacts facts{.form = {.file = skin, .bytes = 1}, .kind = things::ModelKind::Skin};
    ASSERT_EQ(desk_->records().import_model(person, facts, {}), std::nullopt);
    community_->step(transport_, sessions_, step(), now_);
    EXPECT_EQ(wear(kAnn, look), std::nullopt);
    EXPECT_EQ(*sessions_.find(kAnn)->look(), look);
    for (const auto is_hidden : {true, false}) {
        ASSERT_FALSE(desk_->carries_out({.id = 1, .what = land::HideThings{person, is_hidden}}));
        community_->step(transport_, sessions_, step(), now_);
        EXPECT_EQ(*sessions_.find(kAnn)->look(), is_hidden ? look_of("gita") : look);
    }
}

}  // namespace
}  // namespace vw::server
