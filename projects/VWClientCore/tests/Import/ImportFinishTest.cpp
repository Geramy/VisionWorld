#include <VWClientCore/Import/ImportFinish.hpp>

#include <VWShared/Packets/Objects/ModelWire.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <variant>

namespace vw::client {
namespace {

using files::FileState;

class ImportFinishTest : public testing::Test {
protected:
    ImportFinishTest() {
        inventory_->begin_visit();
        const auto content = std::make_shared<const ByteBuffer>(1000);
        const auto hash = Sha256::of(*content);
        form_.file = hash;
        finish_.emplace(ImportFinish::Wanted{{{hash, files::FileKind::Model, content}}, form_, "Chair"}, link_,
                        inventory_);
    }

    void end(FileState state) {
        link_->note(form_.file, {.sent = 1000, .end = state});
        finish_->tend(now_);
    }

    things::ModelForm form_{.bytes = 1000, .triangles = 12, .made = things::ThingSize::cube(1000)};
    std::shared_ptr<FileLink> link_ = std::make_shared<FileLink>();
    std::shared_ptr<InventoryLink> inventory_ = std::make_shared<InventoryLink>();
    std::optional<ImportFinish> finish_;
    TimePoint now_{};
};

TEST_F(ImportFinishTest, OnceItIsThereItLiesInTheInventory) {
    finish_->tend(now_);
    EXPECT_TRUE(inventory_->take_orders().empty());
    end(FileState::Kept);
    finish_->tend(now_);
    const auto orders = inventory_->take_orders();
    ASSERT_EQ(orders.size(), 1U);
    const auto& request = std::get<inventory::InventoryRequest>(orders[0].wish);
    const auto& item = std::get<inventory::KeepItem>(request);
    EXPECT_EQ(item.kind, inventory::EntryKind::Thing);
    EXPECT_EQ(item.name, "Chair");
    EXPECT_EQ(packets::ModelWire::read_bytes(item.content), form_);
    EXPECT_FALSE(finish_->is_done());
    inventory_->settle(orders[0].number, {.made = inventory::EntryId{7}});
    finish_->tend(now_);
    EXPECT_TRUE(finish_->is_done());
    EXPECT_TRUE(finish_->problem().empty());
}

TEST_F(ImportFinishTest, SaysWhyTheWorldDidNotTakeIt) {
    end(FileState::Full);
    EXPECT_EQ(finish_->problem(), ImportUpload::words_for(FileState::Full));
    EXPECT_TRUE(inventory_->take_orders().empty());
}

TEST_F(ImportFinishTest, SaysWhyTheInventoryDidNotTakeIt) {
    end(FileState::Kept);
    const auto orders = inventory_->take_orders();
    ASSERT_EQ(orders.size(), 1U);
    inventory_->settle(orders[0].number, {.refusal = land::Refusal::Busy});
    finish_->tend(now_);
    EXPECT_FALSE(finish_->is_done());
    EXPECT_FALSE(finish_->problem().empty());
}

}  // namespace
}  // namespace vw::client
