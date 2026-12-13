#include "LandTown.hpp"

namespace vw::server {
namespace {

using land::Action;
using land::LandOption;
using land::LandState;
using land::Refusal;

class LandInspectorTest : public LandTown {
protected:
    static inline const land::CityPlace kCity = kCities.at(3, 3);

    static wire::WorldPosition in(const land::CityPlace& city, const land::Tile& tile) {
        constexpr auto kSize = static_cast<float>(land::Tile::kSizeMetres);
        return things::CityFrame{city}.on_ground((static_cast<float>(tile.x) + 0.5F) * kSize,
                                                 (static_cast<float>(tile.z) + 0.5F) * kSize);
    }

    land::LandFacts ask_about(PeerId peer, const land::CityPlace& city, const land::Tile& tile) {
        now_ += std::chrono::seconds{1};
        const auto answer = desk_->ask(peer, packets::VWLandQuestionPacket{1, in(city, tile)}, now_);
        EXPECT_TRUE(answer);
        return answer ? answer->facts() : land::LandFacts{};
    }

    static land::LandOptions options(std::initializer_list<LandOption> wanted) {
        land::LandOptions all;
        for (const auto option : wanted) {
            all.add(option);
        }
        return all;
    }
};

TEST_F(LandInspectorTest, SaysWhetherFreeLandCanBeClaimed) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob, std::nullopt, DeviceKey{7}));
    const auto free = ask_about(kAnn, kCity, {});
    EXPECT_EQ(free.state, LandState::Free);
    EXPECT_EQ(free.area, std::nullopt);
    EXPECT_EQ(free.options, options({LandOption::Claim}));
    EXPECT_EQ(free.claim_refusal, std::nullopt);

    const auto spawn = ask_about(kAnn, kCities.at(0, 0), {});
    EXPECT_TRUE(spawn.options.empty());
    EXPECT_EQ(spawn.claim_refusal, Refusal::KeptForAll);
    EXPECT_EQ(ask_about(kBob, kCity, {}).claim_refusal, Refusal::NoSuchPerson) << "a guest";

    EXPECT_FALSE(ask(kAnn, land::ClaimCity{.place = kCity, .name = "City"}).refusal())
        << "what it says is true";
    EXPECT_EQ(ask_about(kAnn, kCities.at(4, 4), {}).claim_refusal, Refusal::HasFreeCity);
}

TEST_F(LandInspectorTest, OffersOwnersWhatTheyCanDoAndOthersNothing) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob));
    const auto city = claim(kAnn, kCity);
    const auto whole = ask_about(kAnn, kCity, {10, 10});
    EXPECT_EQ(whole.state, LandState::Owned);
    EXPECT_EQ(whole.area, city);
    EXPECT_EQ(whole.actions, land::ActionSet::all());
    EXPECT_EQ(whole.claim_refusal, std::nullopt);
    EXPECT_TRUE(whole.options.contains(LandOption::Split));
    EXPECT_TRUE(whole.options.contains(LandOption::Give));
    EXPECT_TRUE(whole.options.contains(LandOption::ManageRights));
    EXPECT_FALSE(whole.options.contains(LandOption::Merge)) << "there is nothing to join";

    const auto parcel = AreaId{
        ask(kAnn, land::SplitArea{.area = city, .piece = land::TileSet::rectangle({10, 10}, 2, 2)})
            .made()};
    const auto small = ask_about(kAnn, kCity, {11, 11});
    EXPECT_EQ(small.area, parcel);
    EXPECT_TRUE(small.options.contains(LandOption::Merge));
    EXPECT_FALSE(small.options.contains(LandOption::Split)) << "it is too small";

    const auto others = ask_about(kBob, kCity, {11, 11});
    EXPECT_EQ(others.state, LandState::Owned);
    EXPECT_EQ(others.actions, land::ActionSet{Action::Enter});
    EXPECT_TRUE(others.options.empty());
}

TEST_F(LandInspectorTest, TellsClosedLandAndRoadsApart) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob));
    const auto city = claim(kAnn, kCity);
    ASSERT_FALSE(ask(kAnn, land::GiveRight{.area = city, .to = land::Everyone{}, .grant = {}})
                     .refusal());
    EXPECT_EQ(ask_about(kBob, kCity, {}).state, LandState::Closed);
    EXPECT_EQ(ask_about(kAnn, kCity, {}).state, LandState::Owned);

    ASSERT_FALSE(ask(kAnn, land::SetRoad{.area = city, .is_road = true}).refusal());
    EXPECT_EQ(ask_about(kBob, kCity, {}).state, LandState::Road);
}

TEST_F(LandInspectorTest, KeepsQuietWhenSomeoneNeverStopsAsking) {
    ASSERT_TRUE(enter(kAnn));
    const packets::VWLandQuestionPacket question{1, in(kCity, {})};
    for (std::size_t i = 0; i < rules_.questions_in_a_row; ++i) {
        EXPECT_TRUE(desk_->ask(kAnn, question, now_));
    }
    EXPECT_FALSE(desk_->ask(kAnn, question, now_));
    EXPECT_TRUE(desk_->ask(kAnn, question, now_ + rules_.time_per_question));
}

}  // namespace
}  // namespace vw::server
