#include <VWLand/Access/AccessList.hpp>

#include <gtest/gtest.h>

namespace vw::land {
namespace {

constexpr Time kEarly{std::chrono::seconds{100}};
constexpr Time kLate{std::chrono::seconds{200}};

TEST(AccessListTest, NarrowingNeverOpensAnything) {
    const AccessList one{.area = AreaId{1},
                         .grants = {{Everyone{}, {{Action::Enter}, {}}},
                                    {PersonId{5}, {{Action::Build, Action::Copy}, {kLate}}},
                                    {PersonId{6}, {{Action::Build}, {}}}},
                         .bans = {{PersonId{7}, {kEarly}}, {PersonId{8}, {kEarly}}}};
    const AccessList other{.area = AreaId{2},
                           .grants = {{PersonId{5}, {{Action::Build, Action::Transfer}, {kEarly}}},
                                      {PersonId{6}, {{Action::Copy}, {}}}},
                           .bans = {{PersonId{7}, {}}, {PersonId{9}, {kLate}}}};
    const AccessList both{.area = AreaId{1},
                          .grants = {{PersonId{5}, {{Action::Build}, {kEarly}}}},
                          .bans = {{PersonId{7}, {}}, {PersonId{8}, {kEarly}}, {PersonId{9}, {kLate}}}};
    EXPECT_EQ(one.narrowed_by(other), both);
    EXPECT_EQ(one.narrowed_by(one), one);
}

TEST(AccessListTest, DropsWhatHasEnded) {
    const AccessList list{.area = AreaId{1},
                          .grants = {{PersonId{5}, {{Action::Build}, {kEarly}}},
                                     {PersonId{6}, {{Action::Build}, {kLate}}}},
                          .bans = {{PersonId{7}, {kEarly}}, {PersonId{8}, {}}}};
    const auto left = list.without_ended(kEarly);
    EXPECT_EQ(left.grants.size(), 1U);
    EXPECT_TRUE(left.grants.contains(PersonId{6}));
    EXPECT_EQ(left.bans.size(), 1U);
    EXPECT_TRUE(left.bans.contains(PersonId{8}));
}

TEST(ActionSetTest, CopyAndTransferAreSeparate) {
    EXPECT_FALSE(ActionSet{Action::Copy}.contains(Action::Transfer));
    EXPECT_FALSE(ActionSet{Action::Transfer}.contains(Action::Copy));
    EXPECT_TRUE(ActionSet::all().includes({Action::Copy, Action::Transfer}));
    EXPECT_EQ(ActionSet::from_bits(0xFF), ActionSet::all()) << "unknown bits mean nothing";
}

}  // namespace
}  // namespace vw::land
