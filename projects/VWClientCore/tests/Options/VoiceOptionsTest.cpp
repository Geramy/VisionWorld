#include <VWClientCore/Options/VoiceOptions.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

namespace vw::client {
namespace {

using Ids = std::vector<std::string>;

class VoiceOptionsTest : public testing::Test {
protected:
    VoiceOptionsTest() {
        VoiceOptions::add(options_, neighbours_);
        neighbours_->keeps_private = true;
    }

    [[nodiscard]] Ids ids(const Target& target) const {
        Ids found;
        for (const auto& option : options_.for_target(target)) {
            found.push_back(option.id);
        }
        return found;
    }

    Target ann_{.abilities = {Ability::Person}, .metres_away = 2.0F, .player = PlayerId{1}};
    Target bob_{.abilities = {Ability::Person}, .metres_away = 2.0F, .player = PlayerId{2}};
    std::shared_ptr<NeighbourLink> neighbours_ = std::make_shared<NeighbourLink>();
    OptionList options_;
};

TEST_F(VoiceOptionsTest, OnePersonCanBeMutedAndHeardAgain) {
    EXPECT_EQ(ids(ann_), (Ids{"mute", "mute-everybody"}));
    EXPECT_TRUE(options_.act("mute", ann_));
    EXPECT_TRUE(neighbours_->mutes.is_muted(ann_.player));
    EXPECT_FALSE(neighbours_->mutes.is_muted(bob_.player));
    EXPECT_EQ(ids(ann_), (Ids{"unmute", "mute-everybody"}));
    EXPECT_TRUE(options_.act("unmute", ann_));
    EXPECT_FALSE(neighbours_->mutes.is_muted(ann_.player));
}

TEST_F(VoiceOptionsTest, EverybodyIsMutedInOneStepAndOnePersonStaysMutedAfterwards) {
    EXPECT_TRUE(options_.act("mute", ann_));
    EXPECT_TRUE(options_.act("mute-everybody", ann_));
    EXPECT_TRUE(neighbours_->mutes.is_muted(bob_.player));
    EXPECT_EQ(ids(bob_), Ids{"unmute-everybody"});
    EXPECT_TRUE(options_.act("unmute-everybody", bob_));
    EXPECT_FALSE(neighbours_->mutes.is_muted(bob_.player));
    EXPECT_TRUE(neighbours_->mutes.is_muted(ann_.player));
}

TEST_F(VoiceOptionsTest, NothingIsOfferedWhereNobodyIsHeard) {
    neighbours_->keeps_private = false;
    EXPECT_EQ(ids(ann_), Ids{});
}

}  // namespace
}  // namespace vw::client
