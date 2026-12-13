#include "../Support/LandWorld.hpp"

#include <atomic>
#include <thread>

namespace vw::storage {
namespace {

using namespace land;

/// Two world servers on one database.
class SharedDatabaseTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (IsSkipped()) {
            return;
        }
        make_tables();
        LandWorld{address(), 1}.enrol_everyone();
        first_ = std::make_unique<LandWorld>(address(), 1);
        second_ = std::make_unique<LandWorld>(address(), 2);
    }

    void TearDown() override {
        first_.reset();
        second_.reset();
        TestDatabase::TearDown();
    }

    /// A city of Ann that both servers know.
    AreaId shared_city() {
        const auto city = first_->claim(kAnn, {});
        second_ = std::make_unique<LandWorld>(address(), 2);
        return city;
    }

    std::unique_ptr<LandWorld> first_;
    std::unique_ptr<LandWorld> second_;
};

TEST_F(SharedDatabaseTest, OnlyOneGetsAPlace) {
    EXPECT_NE(first_->claim(kAnn, kCities.at(4, 4)), AreaId{});
    const auto late = second_->ask(kBob, &AreaCommands::claim, kCities.at(4, 4), "Mine");
    EXPECT_EQ(late.refusal(), Refusal::Overtaken);
    EXPECT_TRUE(second_->books().land.area_at(kCities.place(4, 4, {1, 0, 1}))->is_owned_by(kAnn))
        << "and the second now knows whose it is";
    const auto across =
        CityPlace::facing_north(kCities.place(4, 4, {900.0F, 0.0F, 900.0F}));
    EXPECT_EQ(second_->claim(kBob, across), AreaId{}) << "some of it is Ann's";
    EXPECT_NE(second_->claim(kBob, kCities.at(5, 4)), AreaId{});
}

TEST_F(SharedDatabaseTest, NobodyGetsTwoFreeCities) {
    EXPECT_NE(first_->claim(kAnn, kCities.at(0, 0)), AreaId{});
    EXPECT_EQ(second_->claim(kAnn, kCities.at(1, 0)), AreaId{});
    EXPECT_EQ(count("SELECT count(*) FROM cities"), 1);
}

TEST_F(SharedDatabaseTest, ACityThatChangedIsNotChangedBlindly) {
    const auto city = shared_city();
    ASSERT_TRUE(first_->ask(kAnn, &AreaCommands::transfer, city, kBob));
    const auto late = second_->ask(kAnn, &AreaCommands::transfer, city, kCat);
    EXPECT_EQ(late.refusal(), Refusal::Overtaken);
    EXPECT_TRUE(second_->books().land.areas().find(city)->is_owned_by(kBob));
    EXPECT_EQ(second_->ask(kAnn, &AreaCommands::transfer, city, kCat).refusal(), Refusal::NotYours);
}

TEST_F(SharedDatabaseTest, RightsCountAsAChangeToTheCity) {
    const auto city = shared_city();
    ASSERT_TRUE(first_->ask(kAnn, &AreaCommands::ban, city, kBob, Term{}));
    EXPECT_EQ(second_->ask(kAnn, &AreaCommands::ban, city, kCat, Term{}).refusal(),
              Refusal::Overtaken);
    ASSERT_TRUE(second_->ask(kAnn, &AreaCommands::ban, city, kCat, Term{}));
    EXPECT_EQ(second_->books().access.of(city).bans.size(), 2U) << "both bans are there";
}

TEST_F(SharedDatabaseTest, TheSameHoldsForAllThatTwoCanChange) {
    const auto city = first_->claim(kAnn, {});
    const auto state = first_->ask(kAnn, &RegionCommands::found, city, "State");
    ASSERT_TRUE(state);
    const auto founded = first_->ask(kAnn, &PeopleCommands::found_group, "Club");
    ASSERT_TRUE(founded);
    const auto group = founded->people.groups.put.front().id;
    second_ = std::make_unique<LandWorld>(address(), 2);

    const auto only_one = [&](const auto& change) {
        EXPECT_TRUE(change(*first_));
        EXPECT_EQ(change(*second_).refusal(), Refusal::Overtaken);
    };
    only_one([&](LandWorld& world) {
        return world.ask(kAnn, &AreaCommands::set_limits, city, CityLimits{-5.0F, 5.0F, 5.0F});
    });
    only_one([&](LandWorld& world) {
        return world.ask(kAnn, &PeopleCommands::add_role, group, Role{"Guest", {}, false});
    });
    only_one([&](LandWorld& world) {
        return world.operate(&OperatorCommands::suspend, kBob, std::optional{Term{}});
    });
    const auto other = first_->claim(kCat, kCities.at(1, 0));
    second_ = std::make_unique<LandWorld>(address(), 2);
    only_one([&](LandWorld& world) {
        return world.ask(kAnn, &RegionCommands::invite, state->regions.put.front().id,
                         std::vector{other});
    });
}

TEST_F(SharedDatabaseTest, OtherCitiesDoNotGetInTheWay) {
    const auto city = shared_city();
    ASSERT_NE(second_->claim(kBob, kCities.at(1, 0)), AreaId{});
    EXPECT_TRUE(first_->ask(kAnn, &AreaCommands::ban, city, kBob, Term{}));
}

TEST_F(SharedDatabaseTest, APersonIsNotRemovedFromUnderAGroup) {
    const auto founded = first_->ask(kAnn, &PeopleCommands::found_group, "Club");
    ASSERT_TRUE(founded);
    ASSERT_TRUE(first_->ask(kAnn, &PeopleCommands::invite, founded->people.groups.put.front().id,
                            kBob));
    EXPECT_EQ(second_->operate(&OperatorCommands::remove, kBob).refusal(), Refusal::Overtaken);
    ASSERT_TRUE(second_->operate(&OperatorCommands::remove, kBob));
    EXPECT_EQ(count("SELECT count(*) FROM group_invitations"), 0);
}

TEST_F(SharedDatabaseTest, ANewcomerAtTwoServersIsOnePerson) {
    const PersonKey key{{5}};
    ASSERT_TRUE(first_->operate(&OperatorCommands::admit, Arrival{key, DeviceKey{6}, "Ann"}));
    EXPECT_EQ(second_->operate(&OperatorCommands::admit, Arrival{key, DeviceKey{7}, "Ann"}).refusal(),
              Refusal::Overtaken);
    ASSERT_TRUE(second_->operate(&OperatorCommands::admit, Arrival{key, DeviceKey{7}, "Ann"}));
    EXPECT_EQ(second_->books().people.person_with(key), first_->books().people.person_with(key));
    EXPECT_EQ(count("SELECT count(*) FROM devices"), 2);
}

TEST_F(SharedDatabaseTest, AnEndedFriendshipIsNotTakenForANewOne) {
    ASSERT_TRUE(first_->ask(kAnn, &PeopleCommands::befriend, kBob));
    second_ = std::make_unique<LandWorld>(address(), 2);
    ASSERT_TRUE(first_->ask(kAnn, &PeopleCommands::unfriend, kBob));
    ASSERT_TRUE(first_->ask(kBob, &PeopleCommands::befriend, kAnn));
    EXPECT_EQ(second_->ask(kBob, &PeopleCommands::befriend, kAnn).refusal(), Refusal::Overtaken);
}

TEST_F(SharedDatabaseTest, OfManyChangesAtOnceNoneIsLost) {
    constexpr std::uint64_t kEach = 50;
    for (std::uint64_t i = 0; i < kEach; ++i) {
        ASSERT_TRUE(first_->operate(&OperatorCommands::enrol, PersonId{1'000 + i}));
        ASSERT_TRUE(first_->operate(&OperatorCommands::enrol, PersonId{2'000 + i}));
    }
    const auto city = shared_city();
    std::atomic<std::uint64_t> stored = 0;
    std::atomic<std::uint64_t> overtaken = 0;
    const auto work = [&](LandWorld& world, std::uint64_t start) {
        for (std::uint64_t i = 0; i < kEach; ++i) {
            while (true) {
                const auto outcome =
                    world.ask(kAnn, &AreaCommands::ban, city, PersonId{start + i}, Term{});
                if (outcome) {
                    ++stored;
                    break;
                }
                ASSERT_EQ(outcome.refusal(), Refusal::Overtaken);
                ++overtaken;
            }
        }
    };
    std::thread other{[&] { work(*second_, 2'000); }};
    work(*first_, 1'000);
    other.join();
    EXPECT_EQ(stored, 2 * kEach);
    EXPECT_EQ(count("SELECT count(*) FROM bans"), static_cast<std::int64_t>(2 * kEach));
    RecordProperty("overtaken", static_cast<int>(overtaken));
}

}  // namespace
}  // namespace vw::storage
