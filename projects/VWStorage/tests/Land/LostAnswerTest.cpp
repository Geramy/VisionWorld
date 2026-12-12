#include "../Support/LandWorld.hpp"
#include "../Support/UnreliableLink.hpp"

#include <VWLand/Storage/ThreadedJournal.hpp>

#include <chrono>

namespace vw::storage {
namespace {

using namespace land;
using namespace std::chrono_literals;

/// A world server whose way to the database fails.
class LostAnswerTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (IsSkipped()) {
            return;
        }
        make_tables();
        link_ = std::make_unique<UnreliableLink>(server());
        store_ = std::make_unique<PostgresLandStore>(address(link_->address()));
        ASSERT_TRUE(store_->load(1));
        LandChanges ann;
        ann.people.people.put.push_back({.id = kAnn, .name = {}, .suspended = {}});
        ASSERT_EQ(store_->save(ann), Saving::Saved);
    }

    void TearDown() override {
        store_.reset();
        link_.reset();
        TestDatabase::TearDown();
    }

    static LandChanges city() {
        LandChanges changes;
        changes.land.cities.put.push_back(
            {.id = AreaId{9}, .place = {}, .name = "City", .founder = kAnn, .limits = {}});
        changes.land.areas.put.push_back({.id = AreaId{9},
                                          .city = AreaId{9},
                                          .place = {},
                                          .owner = kAnn,
                                          .tiles = TileSet::whole_city(),
                                          .offer = {}});
        changes.log.push_back({.at = kNow, .by = kAnn, .deed = Deed::Claimed, .about = 9});
        return changes;
    }

    std::unique_ptr<UnreliableLink> link_;
    std::unique_ptr<PostgresLandStore> store_;
};

TEST_F(LostAnswerTest, AChangeWhoseAnswerGotLostIsNotStoredTwice) {
    link_->lose_answer_to("COMMIT");
    ASSERT_EQ(store_->save(city()), Saving::Unreachable);
    EXPECT_EQ(count("SELECT count(*) FROM cities"), 1) << "it was kept, but we cannot know";
    EXPECT_EQ(store_->save(city()), Saving::Saved);
    EXPECT_EQ(count("SELECT count(*) FROM land_log"), 1);

    LandChanges renamed;
    renamed.land.cities.put = city().land.cities.put;
    renamed.land.cities.put.front().name = "New name";
    EXPECT_EQ(store_->save(renamed), Saving::Saved) << "versions are still right";
}

TEST_F(LostAnswerTest, AChangeThatNeverArrivedIsStoredTheSecondTime) {
    for (const auto* question : {"COMMIT", "INSERT INTO areas", "UPDATE servers"}) {
        link_->lose_question(question);
        ASSERT_EQ(store_->save(city()), Saving::Unreachable);
        EXPECT_EQ(count("SELECT count(*) FROM cities"), 0) << question;
    }
    EXPECT_EQ(store_->save(city()), Saving::Saved);
    EXPECT_EQ(count("SELECT count(*) FROM cities"), 1);
}

TEST_F(LostAnswerTest, ASilentDatabaseDoesNotHoldUsForEver) {
    link_->set(UnreliableLink::Mood::Silent);
    const auto start = std::chrono::steady_clock::now();
    EXPECT_EQ(store_->save(city()), Saving::Unreachable);
    EXPECT_LT(std::chrono::steady_clock::now() - start, Connection::kPatience + 3s);
    link_->set(UnreliableLink::Mood::Good);
    EXPECT_EQ(store_->save(city()), Saving::Saved);
}

TEST_F(LostAnswerTest, TheWorldGoesOnWhileTheDatabaseIsGone) {
    constexpr std::uint16_t kServer = 2;
    constexpr int kChanges = 20;
    PostgresLandStore store{address(link_->address())};
    const auto stored = store.load(kServer);
    ASSERT_TRUE(stored);
    ThreadedJournal<PostgresLandStore> journal{store, kServer};
    LandOffice<ThreadedJournal<PostgresLandStore>> office{journal, *stored, kServer};

    link_->set(UnreliableLink::Mood::Cut);
    auto longest = 0ns;
    for (std::uint64_t i = 0; i < kChanges; ++i) {
        const auto start = std::chrono::steady_clock::now();
        ASSERT_TRUE(office.operate(kNow, &OperatorCommands::enrol, PersonId{100 + i}));
        ASSERT_TRUE(office.settle().empty());
        longest = std::max(longest, std::chrono::steady_clock::now() - start);
        std::this_thread::sleep_for(10ms);
    }
    EXPECT_LT(longest, 1s) << "a busy machine may be slow, but not this slow";
    EXPECT_FALSE(journal.is_reachable());

    link_->set(UnreliableLink::Mood::Good);
    ASSERT_TRUE(journal.drain(kChanges * Connection::kPatience)) << "each waits for the disk";
    EXPECT_EQ(office.settle().size(), std::size_t{kChanges});
    EXPECT_EQ(count("SELECT count(*) FROM people"), kChanges + 1);
}

}  // namespace
}  // namespace vw::storage
