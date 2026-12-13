#include "../Support/InventoryFixture.hpp"

#include <VWInventory/Office/InventoryOffice.hpp>
#include <VWInventory/Storage/MemoryInventoryStore.hpp>

#include <atomic>
#include <thread>

namespace vw::inventory {
namespace {

using namespace std::chrono_literals;
using land::Refusal;
using land::Saving;
using Rules = InventoryRules;

/// A store that answers as it is told to.
class MoodyStore : public IInventoryStore<MoodyStore> {
public:
    std::atomic<Saving> mood = Saving::Saved;
    std::atomic<std::size_t> attempts = 0;
    MemoryInventoryStore kept;

private:
    friend class IInventoryStore<MoodyStore>;

    std::optional<StoredInventory> do_load(PersonId owner) {
        return mood == Saving::Unreachable ? std::nullopt : kept.load(owner);
    }
    Saving do_save(const InventoryChange& change) {
        ++attempts;
        const auto now = mood.load();
        return now == Saving::Saved ? kept.save(change) : now;
    }
    std::optional<ByteBuffer> do_read(const ContentHash& hash) { return kept.read(hash); }
    bool do_clear_after(PersonId gone) { return kept.clear_after(gone); }
    std::optional<Models> do_unused_of(const Models& models) { return kept.unused_of(models); }
};

class InventoryOfficeTest : public testing::Test {
protected:
    /// Ticks until that much has happened.
    std::vector<InventoryNews> settle(std::size_t count) {
        std::vector<InventoryNews> all;
        const auto give_up_at = std::chrono::steady_clock::now() + 20s;
        while (all.size() < count && std::chrono::steady_clock::now() < give_up_at) {
            for (auto& one : office_.settle()) {
                all.push_back(std::move(one));
            }
            std::this_thread::sleep_for(1ms);
        }
        EXPECT_EQ(all.size(), count);
        return all;
    }

    void open(PersonId owner) {
        office_.open(owner);
        EXPECT_EQ(std::get<InventoryReady>(settle(1).at(0)).owner, owner);
    }
    land::Outcome<Ticket> make(const std::string& name, PersonId owner = kAnn) {
        return office_.run(owner, kNow, &Rules::make_folder, kTop, name);
    }
    [[nodiscard]] std::size_t size_of(PersonId owner) const { return office_.find(owner)->tree().size(); }

    std::shared_ptr<MoodyStore> store_ = std::make_shared<MoodyStore>();
    InventoryOffice<MoodyStore> office_{store_, {}, 5};
};

TEST_F(InventoryOfficeTest, LoadsWhoIsHereAndForgetsWhoLeft) {
    EXPECT_EQ(make("Early").refusal(), Refusal::Busy);
    open(kAnn);
    office_.open(kAnn);
    ASSERT_TRUE(make("House"));
    settle(1);
    office_.close(kAnn);
    EXPECT_NE(office_.find(kAnn), nullptr) << "a second headset is still here";
    office_.close(kAnn);
    EXPECT_EQ(office_.find(kAnn), nullptr);
    open(kAnn);
    EXPECT_EQ(size_of(kAnn), 1U);
}

TEST_F(InventoryOfficeTest, NothingIsLostWhenTheyLeaveBeforeItIsStored) {
    open(kAnn);
    store_->mood = Saving::Unreachable;
    ASSERT_TRUE(make("House"));
    office_.close(kAnn);
    store_->mood = Saving::Saved;
    EXPECT_TRUE(std::get<RequestSettled>(settle(1).at(0)).outcome);
    EXPECT_EQ(office_.find(kAnn), nullptr);
    EXPECT_EQ(store_->kept.load(kAnn)->entries.size(), 1U);
}

TEST_F(InventoryOfficeTest, TellsWhichFoldersAChangeTouched) {
    open(kAnn);
    const auto house = make("House");
    const auto made = std::get<RequestSettled>(settle(1).at(0));
    EXPECT_EQ(made.ticket, *house);
    EXPECT_TRUE(made.left.empty());
    const auto id = (*made.outcome)->edits.entries.put.front().id;
    ASSERT_TRUE(office_.run(kAnn, kNow, &Rules::throw_away, Rules::Ids{id}));
    EXPECT_EQ(std::get<RequestSettled>(settle(1).at(0)).left, std::vector<EntryId>{kTop});
}

TEST_F(InventoryOfficeTest, ChangesWaitWhileNobodyAnswers) {
    open(kAnn);
    open(kBob);
    store_->mood = Saving::Unreachable;
    for (const auto owner : {kAnn, kBob, kAnn, kBob, kAnn}) {
        ASSERT_TRUE(make("Folder", owner));
    }
    EXPECT_EQ(make("One too many").refusal(), Refusal::Busy);
    while (store_->attempts < 3) {
        std::this_thread::sleep_for(1ms);
    }
    EXPECT_TRUE(office_.settle().empty());
    store_->mood = Saving::Saved;
    settle(5);
    EXPECT_TRUE(office_.finish(1s));
    EXPECT_EQ(store_->kept.load(kAnn)->entries.size(), 3U);
    EXPECT_EQ(store_->kept.load(kBob)->entries.size(), 2U);
}

TEST_F(InventoryOfficeTest, WhoeverIsOvertakenSeesWhatTheOtherDid) {
    open(kAnn);
    open(kBob);
    InventoryOffice<MoodyStore> other{store_};  // Both threads use it only one after the other.
    other.open(kAnn);
    while (other.find(kAnn) == nullptr) {
        static_cast<void>(other.settle());
    }
    ASSERT_TRUE(other.run(kAnn, kNow, &Rules::make_folder, kTop, "Theirs"));
    ASSERT_TRUE(other.finish(20s));

    ASSERT_TRUE(make("Mine"));
    ASSERT_TRUE(make("Mine too"));
    const auto news = settle(3);
    EXPECT_EQ(std::get<RequestSettled>(news[0]).outcome.refusal(), Refusal::Overtaken);
    EXPECT_EQ(std::get<RequestSettled>(news[1]).outcome.refusal(), Refusal::NotStored);
    EXPECT_EQ(std::get<InventoryReady>(news[2]).owner, kAnn);
    EXPECT_EQ(size_of(kAnn), 1U);
    ASSERT_TRUE(make("Mine"));
    EXPECT_TRUE(std::get<RequestSettled>(settle(1).at(0)).outcome);
    EXPECT_EQ(size_of(kAnn), 2U);
}

TEST_F(InventoryOfficeTest, WhatCannotBeStoredDoesNotTouchOthers) {
    open(kAnn);
    open(kBob);
    store_->mood = Saving::Impossible;
    ASSERT_TRUE(make("Never"));
    while (store_->attempts == 0) {
        std::this_thread::sleep_for(1ms);
    }
    store_->mood = Saving::Saved;
    ASSERT_TRUE(make("Works", kBob));
    settle(3);
    EXPECT_EQ(size_of(kAnn), 0U);
    EXPECT_EQ(size_of(kBob), 1U);
}

TEST_F(InventoryOfficeTest, ReadsWhatIsInAnItem) {
    open(kAnn);
    ASSERT_TRUE(office_.run(kAnn, kNow, &Rules::keep, kTop, EntryKind::Note, "List", text("Milk")));
    const auto id = *office_.find(kAnn)->tree().children_of(kTop).begin();
    const auto ticket = office_.read(kAnn, id);
    ASSERT_TRUE(ticket);
    const auto read = std::get<WasRead>(settle(2).at(1));
    EXPECT_EQ(read.ticket, *ticket);
    EXPECT_EQ(read.bytes, text("Milk"));
    EXPECT_EQ(office_.read(kAnn, EntryId{77}).refusal(), Refusal::NoSuchEntry);
}

}  // namespace
}  // namespace vw::inventory
