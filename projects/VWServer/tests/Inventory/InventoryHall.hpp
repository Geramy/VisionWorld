#pragma once

#include "../Ownership/LandTown.hpp"

#include <VWInventory/Storage/MemoryInventoryStore.hpp>
#include <VWServer/Inventory/InventoryDesk.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace vw::server {

/// Ann and Bob and the desk that shows them their things.
class InventoryHall : public LandTown {
protected:
    using EntryId = inventory::EntryId;

    static constexpr EntryId kNotes{5};
    static constexpr EntryId kPlaces{6};
    static constexpr EntryId kTrash = inventory::HomeFolders::kTrash;

    void SetUp() override {
        LandTown::SetUp();
        ASSERT_TRUE(enter(kAnn));
        ASSERT_TRUE(enter(kBob));
        hall_ = std::make_unique<Hall>(things_, world_rules_);
    }

    /// Everyone gets their turn, after everything so far was stored.
    void pass(int steps = 3) {
        for (int i = 0; i < steps; ++i) {
            EXPECT_TRUE(hall_->finish(std::chrono::seconds{10}));
            now_ += std::chrono::milliseconds{100};
            hall_->step(transport_, people(), now_);
        }
    }

    [[nodiscard]] const land::People& people() { return desk_->books().people; }

    /// The answer is in heard(peer), after a `pass`.
    void read(PeerId peer, std::uint32_t request, EntryId item) {
        hall_->hear(transport_, *sessions_.find(peer),
                    packets::VWInventoryReadPacket{request, item}, people(), now_);
        pass();
    }

    std::uint32_t send(PeerId peer, const inventory::InventoryRequest& deed) {
        const auto request = ++requests_;
        hall_->hear(transport_, *sessions_.find(peer),
                    packets::VWInventoryRequestPacket{request, deed}, people(), now_);
        return request;
    }
    packets::VWLandAnswerPacket ask(PeerId peer, const inventory::InventoryRequest& deed) {
        const auto request = send(peer, deed);
        pass();
        return heard(peer).answers.at(request);
    }
    /// The new entry.
    EntryId make(PeerId peer, const inventory::InventoryRequest& deed) {
        const auto answer = ask(peer, deed);
        EXPECT_EQ(answer.refusal(), std::nullopt);
        return EntryId{answer.made()};
    }

    void look(PeerId peer, const inventory::InventoryLook& what) {
        hall_->hear(transport_, *sessions_.find(peer),
                    packets::VWInventoryLookPacket{++looks_, what}, people(), now_);
        pass();
    }

    struct Screen {
        std::map<EntryId, inventory::ShownEntry> entries;
        std::string way;
        bool is_complete = false;

        [[nodiscard]] std::vector<std::string> names() const {
            std::vector<std::string> all;
            for (const auto& [id, shown] : entries) {
                all.push_back(shown.entry.name);
            }
            return all;
        }
    };
    /// What a headset would show after all it heard.
    Screen screen(PeerId peer) {
        Screen shown;
        for (const auto& page : heard(peer).inventory_pages) {
            if (page.starts_over) {
                shown = {};
                for (const auto& step : page.path) {
                    shown.way += "/" + step.name;
                }
            }
            for (const auto& one : page.put) {
                shown.entries.insert_or_assign(one.entry.id, one);
            }
            for (const auto id : page.gone) {
                shown.entries.erase(id);
            }
            shown.is_complete = page.is_complete;
        }
        return shown;
    }

    [[nodiscard]] static ByteBuffer text(std::string_view words) {
        const auto bytes = std::as_bytes(std::span{words});
        return {bytes.begin(), bytes.end()};
    }

    using Hall = InventoryDesk<inventory::MemoryInventoryStore>;
    using Names = std::vector<std::string>;

    WorldRules world_rules_;
    std::shared_ptr<inventory::MemoryInventoryStore> things_ =
        std::make_shared<inventory::MemoryInventoryStore>();
    std::unique_ptr<Hall> hall_;

private:
    std::uint32_t requests_ = 1'000;
    std::uint32_t looks_ = 0;
};

}  // namespace vw::server
