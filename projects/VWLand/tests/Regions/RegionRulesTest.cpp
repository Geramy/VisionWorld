#include <VWLand/Regions/RegionRules.hpp>

#include "../Areas/LandFixture.hpp"

namespace vw::land {
namespace {

class RegionRulesTest : public LandFixture {
protected:
    void SetUp() override {
        ann_ = claim(kAnn, kCities.at(0, 0));
        bob_ = claim(kBob, kCities.at(5, 0));
        cat_ = claim(kCat, kCities.at(-9, 0));
    }

    std::optional<Refusal> run(const Outcome<Changes<Region>>& outcome) {
        if (!outcome) {
            return outcome.refusal();
        }
        regions_.apply(*outcome);
        return std::nullopt;
    }

    AreaId found(const LandOwner& by, AreaId member) {
        EXPECT_EQ(run(region_rules_.found(by, member, "Union")), std::nullopt);
        return AreaId{ids_.last()};
    }

    void join(const LandOwner& leader, AreaId region, const LandOwner& newcomer, AreaId member) {
        EXPECT_EQ(run(region_rules_.invite(leader, region, {member})), std::nullopt);
        EXPECT_EQ(run(region_rules_.accept(newcomer, region, member)), std::nullopt);
    }

    [[nodiscard]] std::optional<AreaId> region_of(AreaId member) const {
        const auto* region = regions_.region_of(member);
        return region == nullptr ? std::nullopt : std::optional{region->id};
    }

    AreaId ann_{};
    AreaId bob_{};
    AreaId cat_{};
    RegionMap regions_;
    RegionRules region_rules_{map_, regions_, ids_};
};

TEST_F(RegionRulesTest, BothSidesAgreeToAJoin) {
    const auto state = found(kAnn, ann_);
    EXPECT_EQ(run(region_rules_.accept(kBob, state, bob_)), Refusal::NotInvited);
    EXPECT_EQ(run(region_rules_.invite(kBob, state, {bob_})), Refusal::NotYours);
    ASSERT_EQ(run(region_rules_.invite(kAnn, state, {bob_})), std::nullopt);
    EXPECT_EQ(region_of(bob_), std::nullopt) << "an invitation moves nobody";
    EXPECT_EQ(run(region_rules_.accept(kAnn, state, bob_)), Refusal::NotYours);
    ASSERT_EQ(run(region_rules_.accept(kBob, state, bob_)), std::nullopt);
    EXPECT_EQ(region_of(bob_), state);
    EXPECT_EQ(run(region_rules_.accept(kBob, state, bob_)), Refusal::NotInvited);
    EXPECT_TRUE(area(bob_).is_owned_by(kBob)) << "joining gives away no land";
}

TEST_F(RegionRulesTest, CitiesJoinStatesAndStatesJoinCountries) {
    const auto parcel = split(kAnn, ann_, TileSet::rectangle({0, 0}, 2, 2));
    EXPECT_EQ(run(region_rules_.found(kAnn, parcel, "No")), Refusal::WrongKind);
    EXPECT_EQ(run(region_rules_.found(kAnn, AreaId{999}, "No")), Refusal::NoSuchArea);
    EXPECT_EQ(run(region_rules_.found(kBob, ann_, "No")), Refusal::NotYours);
    EXPECT_EQ(run(region_rules_.found(kAnn, ann_, "")), Refusal::BadName);

    const auto state = found(kAnn, ann_);
    EXPECT_EQ(run(region_rules_.found(kAnn, ann_, "Twice")), Refusal::AlreadyMember);
    const auto country = found(kAnn, state);
    EXPECT_EQ(regions_.regions().find(country)->kind, RegionKind::Country);
    EXPECT_EQ(run(region_rules_.found(kAnn, country, "No")), Refusal::WrongKind);
    EXPECT_EQ(run(region_rules_.invite(kAnn, country, {bob_})), Refusal::WrongKind);

    const auto other = found(kBob, bob_);
    EXPECT_EQ(run(region_rules_.invite(kAnn, state, {other})), Refusal::WrongKind);
    join(kAnn, country, kBob, other);
    EXPECT_TRUE(regions_.is_within(bob_, country));
    EXPECT_FALSE(regions_.is_within(bob_, state));
    EXPECT_FALSE(regions_.is_within(country, bob_));
}

TEST_F(RegionRulesTest, AnyoneMayLeaveAndTheNextLeads) {
    const auto state = found(kAnn, ann_);
    const auto country = found(kAnn, state);
    join(kAnn, state, kBob, bob_);
    join(kAnn, state, kCat, cat_);
    EXPECT_EQ(run(region_rules_.leave(kBob, ann_)), Refusal::NotYours);
    ASSERT_EQ(run(region_rules_.leave(kAnn, ann_)), std::nullopt);
    EXPECT_EQ(region_rules_.speaker_for(state), LandOwner{kBob});
    EXPECT_EQ(region_rules_.speaker_for(country), LandOwner{kBob});
    EXPECT_EQ(run(region_rules_.leave(kAnn, ann_)), Refusal::NotMember);

    ASSERT_EQ(run(region_rules_.leave(kBob, bob_)), std::nullopt);
    ASSERT_EQ(run(region_rules_.leave(kCat, cat_)), std::nullopt);
    EXPECT_EQ(regions_.regions().size(), 0U) << "empty states and countries are gone";
}

TEST_F(RegionRulesTest, SplittingMovesOnlyThoseWhoAccept) {
    const auto state = found(kAnn, ann_);
    join(kAnn, state, kBob, bob_);
    join(kAnn, state, kCat, cat_);
    EXPECT_EQ(run(region_rules_.split(kAnn, bob_, {}, "New")), Refusal::NotYours);
    EXPECT_EQ(run(region_rules_.split(kBob, bob_, {AreaId{999}}, "New")), Refusal::NotMember);
    ASSERT_EQ(run(region_rules_.split(kBob, bob_, {cat_}, "New")), std::nullopt);
    const auto fresh = AreaId{ids_.last()};
    EXPECT_EQ(region_of(bob_), fresh);
    EXPECT_EQ(region_of(cat_), state);
    ASSERT_EQ(run(region_rules_.accept(kCat, fresh, cat_)), std::nullopt);
    EXPECT_EQ(region_of(cat_), fresh);
    EXPECT_EQ(regions_.regions().find(state)->members, (std::vector{ann_}));
}

TEST_F(RegionRulesTest, MergingEndsWhenTheLastAccepts) {
    const auto one = found(kAnn, ann_);
    const auto two = found(kBob, bob_);
    join(kBob, two, kCat, cat_);
    EXPECT_EQ(run(region_rules_.merge(kAnn, one, one)), Refusal::AlreadyMember);
    EXPECT_EQ(run(region_rules_.merge(kBob, one, two)), Refusal::NotYours);
    ASSERT_EQ(run(region_rules_.merge(kAnn, one, two)), std::nullopt);
    ASSERT_EQ(run(region_rules_.accept(kBob, one, bob_)), std::nullopt);
    EXPECT_TRUE(regions_.regions().contains(two));
    ASSERT_EQ(run(region_rules_.accept(kCat, one, cat_)), std::nullopt);
    EXPECT_FALSE(regions_.regions().contains(two));
    EXPECT_EQ(regions_.regions().find(one)->members, (std::vector{ann_, bob_, cat_}));
}

TEST_F(RegionRulesTest, RemovingACityAlsoForgetsItsInvitations) {
    const auto state = found(kAnn, ann_);
    const auto other = found(kCat, cat_);
    join(kAnn, state, kBob, bob_);
    ASSERT_EQ(run(region_rules_.invite(kCat, other, {bob_})), std::nullopt);
    regions_.apply(region_rules_.remove(bob_));
    EXPECT_EQ(region_of(bob_), std::nullopt);
    EXPECT_EQ(run(region_rules_.accept(kBob, other, bob_)), Refusal::NotInvited);
}

}  // namespace
}  // namespace vw::land
