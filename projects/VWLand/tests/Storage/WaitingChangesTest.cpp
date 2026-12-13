#include "../Office/OfficeFixture.hpp"

#include <VWLand/Storage/ThreadedJournal.hpp>

#include <atomic>
#include <chrono>
#include <thread>

namespace vw::land {
namespace {

using namespace std::chrono_literals;

/// A store that answers as it is told to.
class MoodyStore : public ILandStore<MoodyStore> {
public:
    std::atomic<Saving> mood = Saving::Saved;
    std::atomic<std::size_t> attempts = 0;
    MemoryLandStore kept;

private:
    friend class ILandStore<MoodyStore>;

    std::optional<LandChanges> do_load(std::uint16_t server) { return kept.load(server); }

    Saving do_save(const LandChanges& changes) {
        ++attempts;
        const auto now = mood.load();
        return now == Saving::Saved ? kept.save(changes) : now;
    }
};

class WaitingChangesTest : public testing::Test {
protected:
    using Office = LandOffice<ThreadedJournal<MoodyStore>>;

    void SetUp() override {
        for (const auto person : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(office_.operate(kNow, &OperatorCommands::enrol, person));
        }
        ASSERT_EQ(settle(3).size(), 3U);
    }

    /// Ticks until `count` changes are settled.
    std::vector<Office::Settled> settle(std::size_t count) {
        std::vector<Office::Settled> all;
        const auto give_up_at = std::chrono::steady_clock::now() + 20s;
        while (all.size() < count && std::chrono::steady_clock::now() < give_up_at) {
            for (auto& one : office_.settle()) {
                all.push_back(std::move(one));
            }
            std::this_thread::sleep_for(1ms);
        }
        return all;
    }

    Outcome<Ticket> claim(PersonId by, const CityPlace& place) {
        return office_.run(by, kNow, &AreaCommands::claim, place, "City");
    }

    [[nodiscard]] std::size_t cities() const { return office_.books().land.cities().size(); }

    MoodyStore store_;
    ThreadedJournal<MoodyStore> journal_{store_, 1, 5};
    Office office_{journal_, {}, 1};
};

TEST_F(WaitingChangesTest, AChangeIsTrueOnceItIsStored) {
    store_.mood = Saving::Unreachable;
    const auto ticket = claim(kAnn, kCities.at(0, 0));
    ASSERT_TRUE(ticket);
    EXPECT_TRUE(office_.settle().empty());
    EXPECT_EQ(cities(), 0U) << "players do not see it yet";
    EXPECT_EQ(claim(kBob, kCities.at(0, 0)).refusal(), Refusal::Taken) << "but nobody else can have it";
    EXPECT_EQ(claim(kAnn, kCities.at(0, 0)).refusal(), Refusal::AlreadyOwner) << "and nobody gets it twice";

    store_.mood = Saving::Saved;
    const auto settled = settle(1);
    ASSERT_EQ(settled.size(), 1U);
    EXPECT_EQ(settled[0].ticket, *ticket);
    EXPECT_TRUE(settled[0].outcome);
    EXPECT_EQ(cities(), 1U);
}

TEST_F(WaitingChangesTest, ChangesWaitWhileNobodyAnswersAndThenGoInOrder) {
    store_.mood = Saving::Unreachable;
    ASSERT_TRUE(claim(kAnn, kCities.at(0, 0)));
    ASSERT_TRUE(office_.run(kAnn, kNow, &PeopleCommands::befriend, kBob));
    ASSERT_TRUE(office_.run(kBob, kNow, &PeopleCommands::befriend, kAnn)) << "answers the draft";
    while (store_.attempts < 6) {
        std::this_thread::sleep_for(1ms);
    }
    EXPECT_FALSE(journal_.is_reachable());
    EXPECT_TRUE(office_.settle().empty());

    store_.mood = Saving::Saved;
    EXPECT_EQ(settle(3).size(), 3U);
    EXPECT_TRUE(journal_.is_reachable());
    EXPECT_TRUE(office_.books().people.are_friends(kAnn, kBob));
    EXPECT_EQ(store_.kept.log().size(), 3U + 1U) << "nothing was stored twice";
}

TEST_F(WaitingChangesTest, OnlySoManyWait) {
    store_.mood = Saving::Unreachable;
    for (std::uint64_t i = 0; i < 5; ++i) {
        ASSERT_TRUE(office_.operate(kNow, &OperatorCommands::enrol, PersonId{100 + i}));
    }
    EXPECT_EQ(claim(kAnn, kCities.at(0, 0)).refusal(), Refusal::Busy);
    store_.mood = Saving::Saved;
    ASSERT_EQ(settle(5).size(), 5U);
    EXPECT_TRUE(claim(kAnn, kCities.at(0, 0)));
}

TEST_F(WaitingChangesTest, WhatCannotBeStoredIsUndoneWithAllThatFollowed) {
    store_.mood = Saving::Unreachable;
    ASSERT_TRUE(claim(kAnn, kCities.at(0, 0)));
    ASSERT_TRUE(office_.run(kAnn, kNow, &PeopleCommands::befriend, kBob));
    store_.mood = Saving::Impossible;
    const auto settled = settle(2);
    ASSERT_EQ(settled.size(), 2U);
    EXPECT_EQ(settled[0].outcome.refusal(), Refusal::NotStored);
    EXPECT_EQ(settled[1].outcome.refusal(), Refusal::NotStored);
    EXPECT_EQ(cities(), 0U);

    store_.mood = Saving::Saved;
    ASSERT_TRUE(claim(kBob, kCities.at(0, 0))) << "the place is free again";
    ASSERT_TRUE(claim(kAnn, kCities.at(1, 0))) << "and Ann has not used her free city";
    EXPECT_EQ(settle(2).size(), 2U);
    EXPECT_TRUE(office_.books().land.area_at(kCities.place(0, 0, {1, 0, 1}))->is_owned_by(kBob));
}

TEST_F(WaitingChangesTest, WhoeverIsOvertakenSeesWhatTheOtherDid) {
    LandChanges theirs;
    theirs.people.people.put.push_back({.id = PersonId{77}, .name = {}, .suspended = {}});
    store_.mood = Saving::Unreachable;
    ASSERT_TRUE(claim(kAnn, kCities.at(0, 0)));
    ASSERT_TRUE(claim(kBob, kCities.at(1, 0)));
    // The journal's thread only reads the store once the mood changes.
    ASSERT_EQ(store_.kept.save(theirs), Saving::Saved);
    store_.mood = Saving::Overtaken;
    const auto settled = settle(2);
    ASSERT_EQ(settled.size(), 2U);
    EXPECT_EQ(settled[0].outcome.refusal(), Refusal::Overtaken);
    EXPECT_EQ(settled[1].outcome.refusal(), Refusal::NotStored);
    EXPECT_TRUE(office_.books().people.exists(PersonId{77}));
    EXPECT_EQ(cities(), 0U);

    store_.mood = Saving::Saved;
    ASSERT_TRUE(claim(kAnn, kCities.at(0, 0)));
    EXPECT_TRUE(settle(1).front().outcome);
}

TEST_F(WaitingChangesTest, StoppingStoresWhatWaitsWhenItCan) {
    ASSERT_TRUE(claim(kAnn, kCities.at(0, 0)));
    EXPECT_TRUE(journal_.drain(20s));
    EXPECT_EQ(store_.kept.load(1)->land.cities.put.size(), 1U);
    store_.mood = Saving::Unreachable;
    ASSERT_TRUE(claim(kBob, kCities.at(1, 0)));
    EXPECT_FALSE(journal_.drain(20ms)) << "and does not wait for ever when it cannot";
}

}  // namespace
}  // namespace vw::land
