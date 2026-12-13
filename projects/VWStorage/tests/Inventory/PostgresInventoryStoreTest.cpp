#include "../Support/InventoryWorld.hpp"

#include <VWShared/Inventory/HomeFolders.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>

namespace vw::storage {
namespace {

using namespace inventory;
using land::Saving;
using Rules = InventoryRules;

constexpr PersonId kAnn{1};
constexpr PersonId kBob{0xFFFF'0000'0000'0002U};

class PostgresInventoryStoreTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (IsSkipped()) {
            return;
        }
        make_tables();
        for (const auto person : {kAnn, kBob}) {
            Connection{address()}.run("INSERT INTO people (person, is_suspended) VALUES ($1, false)",
                                      Parameters{person});
        }
    }

    [[nodiscard]] static std::vector<Entry> sorted(std::vector<Entry> entries) {
        std::ranges::sort(entries, {}, &Entry::id);
        return entries;
    }
    [[nodiscard]] static std::vector<Entry> all_in(const EntryTree& tree) {
        std::vector<Entry> all;
        for (std::uint64_t id = HomeFolders::kFirstOwnId; all.size() < tree.size(); ++id) {
            if (const auto* entry = tree.find(EntryId{id})) {
                all.push_back(*entry);
            }
        }
        return all;
    }
};

TEST_F(PostgresInventoryStoreTest, GivesBackWhatWasSaved) {
    InventoryWorld world{address(), kBob};
    EXPECT_TRUE(world.loaded().entries.empty());
    const auto note = world.note("\"Quotes\", {braces} \\ and 東京", "Milk");
    const auto empty = world.note("NULL", "");
    ASSERT_EQ(world.run(&Rules::make_folder, HomeFolders::kAll[0].id, "House"), Saving::Saved);
    ASSERT_EQ(world.run(&Rules::copy, Rules::Ids{note, empty}, kTop), Saving::Saved);
    ASSERT_EQ(world.run(&Rules::write, note, world.bytes_of("Bread")), Saving::Saved);
    ASSERT_EQ(world.run(&Rules::let_next_owner, Rules::Ids{note}, Rights{Right::Copy}),
              Saving::Saved);
    ASSERT_EQ(world.run(&Rules::throw_away, Rules::Ids{note}), Saving::Saved);

    const auto stored = world.loaded();
    EXPECT_EQ(sorted(stored.entries), all_in(world.tree()));
    EXPECT_EQ(stored.entries.size(), 5U);
    EXPECT_EQ(stored.stamp.version, 7U);
    EXPECT_EQ(world.store().read(ContentHash::of(world.bytes_of("Bread"))), world.bytes_of("Bread"));
    EXPECT_EQ(world.store().read(ContentHash::of({})), ByteBuffer{});
}

TEST_F(PostgresInventoryStoreTest, OnlyOneOfTwoServersGetsThrough) {
    InventoryWorld one{address(), kAnn};
    InventoryWorld other{address(), kAnn};
    ASSERT_EQ(one.run(&Rules::make_folder, kTop, "Mine"), Saving::Saved);
    EXPECT_EQ(other.run(&Rules::make_folder, kTop, "Theirs"), Saving::Overtaken);
    EXPECT_EQ(other.run(&Rules::make_folder, kTop, "Built on it"), Saving::Overtaken);
    ASSERT_EQ(one.run(&Rules::make_folder, kTop, "More"), Saving::Saved);
    EXPECT_EQ(one.loaded().entries.size(), 2U);
}

TEST_F(PostgresInventoryStoreTest, ContentsAreKeptOnceAndGoWithTheLastItem) {
    InventoryWorld ann{address(), kAnn};
    InventoryWorld bob{address(), kBob};
    const auto hers = ann.note("List", "Milk");
    const auto his = bob.note("List", "Milk");
    EXPECT_EQ(count("SELECT count(*) FROM contents"), 1);
    const auto forget = [](InventoryWorld& world, EntryId id) {
        ASSERT_EQ(world.run(&Rules::throw_away, Rules::Ids{id}), Saving::Saved);
        ASSERT_EQ(world.run(&Rules::empty_trash), Saving::Saved);
    };
    forget(ann, hers);
    EXPECT_EQ(count("SELECT count(*) FROM contents"), 1);
    forget(bob, his);
    EXPECT_EQ(count("SELECT count(*) FROM contents"), 0);
}

TEST_F(PostgresInventoryStoreTest, AContentIsNeverMissingWhenTwoShareIt) {
    const auto work = [&](PersonId owner) {
        InventoryWorld world{address(), owner};
        for (int i = 0; i < 100; ++i) {
            const auto note = world.note("List", "Milk");
            ASSERT_EQ(world.run(&Rules::throw_away, Rules::Ids{note}), Saving::Saved);
            ASSERT_EQ(world.run(&Rules::empty_trash), Saving::Saved) << world.problem();
        }
    };
    std::thread other{work, kBob};
    work(kAnn);
    other.join();
    EXPECT_EQ(count("SELECT count(*) FROM inventory_entries"), 0);
}

TEST_F(PostgresInventoryStoreTest, GoesWithThePersonAndNeedsOne) {
    InventoryWorld ann{address(), kAnn};
    ann.note("List", "Milk");
    Connection{address()}.run("DELETE FROM people WHERE person = 1");
    EXPECT_EQ(count("SELECT count(*) FROM inventory_entries"), 0);
    EXPECT_NE(ann.run(&Rules::make_folder, kTop, "House"), Saving::Saved);
    InventoryWorld nobody{address(), PersonId{77}};
    EXPECT_NE(nobody.run(&Rules::make_folder, kTop, "House"), Saving::Saved);
}

TEST_F(PostgresInventoryStoreTest, NothingOfSomeoneWhoIsNoMoreStays) {
    InventoryWorld ann{address(), kAnn};
    InventoryWorld bob{address(), kBob};
    ann.note("List", "Milk");
    ann.note("Mine", "Only hers");
    bob.note("List", "Milk");
    Connection{address()}.run("DELETE FROM people WHERE person = 1");
    EXPECT_EQ(count("SELECT count(*) FROM contents"), 2);
    EXPECT_TRUE(bob.store().clear_after(kAnn)) << bob.problem();
    EXPECT_EQ(count("SELECT count(*) FROM contents"), 1);
    EXPECT_EQ(bob.store().read(ContentHash::of(bob.bytes_of("Milk"))), bob.bytes_of("Milk"));
}

TEST_F(PostgresInventoryStoreTest, ClearingNeverTakesAContentThatSomeoneIsAboutToUse) {
    std::atomic<bool> is_done = false;
    std::thread clearing{[&] {
        PostgresInventoryStore store{address()};
        while (!is_done) {
            EXPECT_TRUE(store.clear_after(kAnn));
        }
    }};
    InventoryWorld bob{address(), kBob};
    for (int i = 0; i < 200; ++i) {
        // Left behind by someone, so that it is just being cleared when Bob writes the same.
        Connection{address()}.run("INSERT INTO contents (hash, bytes) VALUES ($1, $2) "
                                  "ON CONFLICT DO NOTHING",
                                  Parameters{ContentHash::of(bob.bytes_of("Milk")).bytes,
                                             ByteView{bob.bytes_of("Milk")}});
        const auto note = bob.note("List", "Milk");
        EXPECT_EQ(bob.store().read(ContentHash::of(bob.bytes_of("Milk"))), bob.bytes_of("Milk"));
        EXPECT_EQ(bob.run(&Rules::give, Rules::Ids{note}, kAnn), Saving::Saved) << bob.problem();
        EXPECT_EQ(bob.run(&Rules::throw_away, Rules::Ids{note}), Saving::Saved);
        EXPECT_EQ(bob.run(&Rules::empty_trash), Saving::Saved) << bob.problem();
        // Only the gift names it now.
        EXPECT_EQ(bob.store().read(ContentHash::of(bob.bytes_of("Milk"))), bob.bytes_of("Milk"));
        Connection{address()}.run("DELETE FROM gifts");
    }
    is_done = true;
    clearing.join();
    EXPECT_TRUE(bob.store().clear_after(kAnn));
    EXPECT_EQ(count("SELECT count(*) FROM contents"), 0);
}

TEST_F(PostgresInventoryStoreTest, TenThousandItemsTakeNoLongerThanAMoment) {
    InventoryWorld world{address(), kAnn};
    ASSERT_EQ(world.run(&Rules::make_folder, kTop, "Box"), Saving::Saved);
    const auto box = *world.tree().children_of(kTop).begin();
    // Doubles what is in the box.
    ASSERT_EQ(world.run(&Rules::keep, box, EntryKind::Note, "Note", world.bytes_of("x")),
              Saving::Saved);
    while (world.tree().size() < 8'000) {
        const auto& inside = world.tree().children_of(box);
        ASSERT_EQ(world.run(&Rules::copy, Rules::Ids{*inside.begin()}, box), Saving::Saved);
        ASSERT_EQ(world.run(&Rules::copy, Rules::Ids{box}, kTop), Saving::Saved);
        const auto twin = *world.tree().children_of(kTop).rbegin();
        ASSERT_EQ(world.run(&Rules::move, Rules::Ids{twin}, box), Saving::Saved);
    }
    const auto start = std::chrono::steady_clock::now();
    EXPECT_EQ(world.loaded().entries.size(), world.tree().size());
    const auto loaded = std::chrono::steady_clock::now();
    ASSERT_EQ(world.run(&Rules::throw_away, Rules::Ids{box}), Saving::Saved);
    ASSERT_EQ(world.run(&Rules::empty_trash), Saving::Saved);
    const auto emptied = std::chrono::steady_clock::now();
    using Milliseconds = std::chrono::duration<double, std::milli>;
    RecordProperty("load_ms", std::to_string(Milliseconds(loaded - start).count()));
    std::printf("loaded in %.0f ms, emptied in %.0f ms\n", Milliseconds(loaded - start).count(),
                Milliseconds(emptied - loaded).count());
    EXPECT_EQ(count("SELECT count(*) FROM inventory_entries"), 0);
    EXPECT_LT(emptied - start, std::chrono::seconds{20});
}

TEST_F(PostgresInventoryStoreTest, AGiftBelongsToNobodyUntilItIsAnswered) {
    InventoryWorld ann{address(), kAnn};
    const auto list = ann.note("List", "Milk");
    ASSERT_EQ(ann.run(&Rules::give, Rules::Ids{list}, kBob), Saving::Saved);
    ASSERT_EQ(ann.run(&Rules::throw_away, Rules::Ids{list}), Saving::Saved);
    ASSERT_EQ(ann.run(&Rules::empty_trash), Saving::Saved);
    EXPECT_EQ(ann.store().read(ContentHash::of(ann.bytes_of("Milk"))), ann.bytes_of("Milk"));

    InventoryWorld bob{address(), kBob};
    const auto gifts = bob.loaded().gifts;
    ASSERT_EQ(gifts.size(), 1U);
    EXPECT_EQ(gifts.front().giver, kAnn);
    EXPECT_EQ(gifts.front().entries.front().name, "List");
    InventoryWorld second{address(), kBob};
    ASSERT_EQ(bob.run(&Rules::take, gifts.front()), Saving::Saved);
    EXPECT_EQ(second.run(&Rules::take, gifts.front()), Saving::Overtaken);
    EXPECT_TRUE(bob.loaded().gifts.empty());
    EXPECT_EQ(bob.loaded().entries.size(), 1U);
}

TEST_F(PostgresInventoryStoreTest, AGiftThatNobodyWantsGoesBackOrAway) {
    InventoryWorld ann{address(), kAnn};
    const auto list = ann.note("List", "Milk");
    ASSERT_EQ(ann.run(&Rules::give, Rules::Ids{list}, kBob), Saving::Saved);
    InventoryWorld bob{address(), kBob};
    ASSERT_EQ(bob.run(&Rules::refuse, bob.loaded().gifts.front()), Saving::Saved);
    EXPECT_TRUE(bob.loaded().gifts.empty());
    EXPECT_TRUE(ann.loaded().gifts.empty()) << "Ann still has hers";

    Connection{address()}.run("UPDATE inventory_entries SET allowed = 4, next_owner = 4",
                              Parameters{});
    InventoryWorld again{address(), kAnn};
    ASSERT_EQ(again.run(&Rules::give, Rules::Ids{list}, kBob), Saving::Saved);
    EXPECT_TRUE(again.loaded().entries.empty());
    ASSERT_EQ(bob.run(&Rules::refuse, bob.loaded().gifts.front()), Saving::Saved);
    const auto back = again.loaded().gifts;
    ASSERT_EQ(back.size(), 1U);
    EXPECT_TRUE(back.front().is_back);
}

}  // namespace
}  // namespace vw::storage
