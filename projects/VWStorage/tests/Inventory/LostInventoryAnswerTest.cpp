#include "../Support/InventoryWorld.hpp"
#include "../Support/UnreliableLink.hpp"

#include <memory>

namespace vw::storage {
namespace {

using namespace inventory;
using land::Saving;
using Rules = InventoryRules;

constexpr PersonId kAnn{1};

/// A server whose way to the database fails.
class LostInventoryAnswerTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (IsSkipped()) {
            return;
        }
        make_tables();
        Connection{address()}.run("INSERT INTO people (person, is_suspended) VALUES (1, false)");
        link_ = std::make_unique<UnreliableLink>(server());
        world_ = std::make_unique<InventoryWorld>(address(link_->address()), kAnn);
    }

    void TearDown() override {
        world_.reset();
        link_.reset();
        TestDatabase::TearDown();
    }

    [[nodiscard]] std::int64_t entries() const {
        return count("SELECT count(*) FROM inventory_entries");
    }

    std::unique_ptr<UnreliableLink> link_;
    std::unique_ptr<InventoryWorld> world_;
};

TEST_F(LostInventoryAnswerTest, AChangeWhoseAnswerGotLostIsNotStoredTwice) {
    for (int version = 1; version <= 2; ++version) {
        const auto change = world_->edit(&Rules::make_folder, kTop, "House");
        link_->lose_answer_to("COMMIT");
        ASSERT_EQ(world_->store().save(*change), Saving::Unreachable);
        EXPECT_EQ(entries(), version) << "it was kept, but we cannot know";
        EXPECT_EQ(world_->store().save(*change), Saving::Saved);
        EXPECT_EQ(entries(), version);
    }
    EXPECT_EQ(world_->run(&Rules::make_folder, kTop, "More"), Saving::Saved);
}

TEST_F(LostInventoryAnswerTest, AChangeThatBreaksInTheMiddleLeavesNothing) {
    ASSERT_EQ(world_->run(&Rules::make_folder, kTop, "First"), Saving::Saved);
    const auto change =
        world_->edit(&Rules::keep, kTop, EntryKind::Note, "List", world_->bytes_of("Milk"));
    for (const auto* question :
         {"UPDATE inventories", "INSERT INTO contents", "INSERT INTO inventory_entries", "COMMIT"}) {
        link_->lose_question(question);
        ASSERT_EQ(world_->store().save(*change), Saving::Unreachable) << question;
        EXPECT_EQ(entries(), 1) << question;
        EXPECT_EQ(count("SELECT count(*) FROM contents"), 0) << question;
    }
    EXPECT_EQ(world_->store().save(*change), Saving::Saved);
    EXPECT_EQ(entries(), 2);
}

}  // namespace
}  // namespace vw::storage
