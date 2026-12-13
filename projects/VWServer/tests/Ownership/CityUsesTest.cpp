#include "LandTown.hpp"

#include <optional>

namespace vw::server {
namespace {

using land::CityUse;

class CityUsesTest : public LandTown {
protected:
    static constexpr land::CityPlace kCity{3, 3};
    static constexpr land::CityPlace kSpawn{0, 0};

    std::optional<CityUse> use_of(const land::CityPlace& city, PeerId asking = kAnn) {
        now_ += std::chrono::seconds{1};
        const auto answer = desk_->ask(
            asking, packets::VWCityUsesQuestionPacket{1, land::CitySquare::around(kSpawn)}, now_);
        return answer ? answer->uses()->at(city) : std::nullopt;
    }
};

TEST_F(CityUsesTest, ShowsToEveryoneWhatIsTaken) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob, std::nullopt, DeviceKey{7}));
    EXPECT_EQ(use_of(kCity), CityUse::Free);
    EXPECT_EQ(use_of(kSpawn), CityUse::KeptForAll);

    claim(kAnn, kCity);
    EXPECT_EQ(use_of(kCity), CityUse::Owned);
    EXPECT_EQ(use_of(kCity, kBob), CityUse::Owned) << "a guest";
    EXPECT_EQ(use_of({4, 3}), CityUse::Free);
    EXPECT_EQ(use_of({30, 3}), std::nullopt) << "too far away";
}

TEST_F(CityUsesTest, ShowsWhatIsLeftWhenAnOwnerLetsGo) {
    ASSERT_TRUE(enter(kAnn));
    ASSERT_TRUE(enter(kBob));
    const auto city = claim(kAnn, kCity);
    const auto piece = AreaId{
        ask(kAnn, land::SplitArea{.area = city, .piece = land::TileSet::rectangle({0, 0}, 4, 4)})
            .made()};
    ASSERT_FALSE(ask(kAnn, land::GiveArea{piece, person(kBob)}).refusal());
    EXPECT_EQ(use_of(kCity), CityUse::Owned);

    const auto let_go = [&](PeerId peer, AreaId area) {
        EXPECT_EQ(ask(peer, land::LetGo{area}).refusal(), land::Refusal::AskedOnce);
        now_ += std::chrono::seconds{2};
        EXPECT_EQ(ask(peer, land::LetGo{area}).refusal(), std::nullopt);
    };
    let_go(kAnn, city);
    EXPECT_EQ(use_of(kCity), CityUse::PartlyFree);
    let_go(kBob, piece);
    EXPECT_EQ(use_of(kCity), CityUse::Free);
}

TEST_F(CityUsesTest, KeepsQuietWhenSomeoneNeverStopsAsking) {
    ASSERT_TRUE(enter(kAnn));
    const packets::VWCityUsesQuestionPacket question{1, land::CitySquare::around(kSpawn)};
    for (std::size_t i = 0; i < rules_.questions_in_a_row; ++i) {
        EXPECT_TRUE(desk_->ask(kAnn, question, now_));
    }
    EXPECT_FALSE(desk_->ask(kAnn, question, now_));
}

}  // namespace
}  // namespace vw::server
