#pragma once

#include <VWInventory/Office/InventoryOffice.hpp>
#include <VWInventory/Rules/InventoryRules.hpp>
#include <VWLand/People/People.hpp>
#include <VWSchemas/inventory/PlaceMark_generated.h>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Inventory/InventoryRequest.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <cstdint>
#include <variant>

namespace vw::server {

/// Brings what a person asks for to the office that keeps their inventory. What is not here
/// cannot be asked for, however a packet is made.
template <typename Office>
class InventoryDeeds {
public:
    using Result = land::Outcome<inventory::Ticket>;

    InventoryDeeds(Office& office, const land::People& people, PersonId by, land::Time now)
        : office_(office), people_(people), by_(by), now_(now) {}

    [[nodiscard]] Result carry_out(const inventory::InventoryRequest& deed) {
        return std::visit(*this, deed);
    }

    Result operator()(const inventory::MakeFolder& make) {
        return run(&Rules::make_folder, make.folder, make.name);
    }
    Result operator()(const inventory::KeepItem& keep) {
        return run(&Rules::keep, keep.folder, keep.kind, keep.name, keep.content);
    }
    /// See `with_place`.
    Result operator()(const inventory::KeepThisPlace&) { return land::Refusal::BadContent; }
    Result operator()(const inventory::WriteItem& write) {
        return run(&Rules::write, write.item, write.content);
    }
    Result operator()(const inventory::RenameEntry& rename) {
        return run(&Rules::rename, rename.entry, rename.name);
    }
    Result operator()(const inventory::MoveEntries& move) {
        return run(&Rules::move, move.entries, move.folder);
    }
    Result operator()(const inventory::CopyEntries& copy) {
        return run(&Rules::copy, copy.entries, copy.folder);
    }
    Result operator()(const inventory::LetNextOwner& let) {
        return run(&Rules::let_next_owner, let.entries, let.rights);
    }
    Result operator()(const inventory::ThrowAway& away) {
        return run(&Rules::throw_away, away.entries);
    }
    Result operator()(const inventory::RestoreEntries& restore) {
        return run(&Rules::restore, restore.entries);
    }
    Result operator()(const inventory::RemoveEntries& remove) {
        return run(&Rules::remove, remove.entries);
    }
    Result operator()(const inventory::EmptyTrash&) { return run(&Rules::empty_trash); }

    Result operator()(const inventory::GiveEntries& give) {
        if (!people_.are_friends(by_, give.to) || people_.has_blocked(by_, give.to) ||
            people_.has_blocked(give.to, by_)) {
            return land::Refusal::NoSuchPerson;
        }
        return run(&Rules::give, give.entries, give.to);
    }
    Result operator()(const inventory::AnswerGift& answer) {
        const auto* ledger = office_.find(by_);
        const auto* gift = ledger == nullptr ? nullptr : ledger->gift(answer.gift);
        if (gift == nullptr) {
            return land::Refusal::NoSuchEntry;
        }
        return run(answer.takes_it ? &Rules::take : &Rules::refuse, *gift);
    }

    /// Fills in where the player stands now, for a deed that asks for it.
    [[nodiscard]] static inventory::InventoryRequest with_place(
        const inventory::InventoryRequest& deed, const PlayerSession& player) {
        const auto* keep = std::get_if<inventory::KeepThisPlace>(&deed);
        if (keep == nullptr) {
            return deed;
        }
        inventory::KeepItem place{.folder = keep->folder,
                                  .kind = inventory::EntryKind::Place,
                                  .name = keep->name,
                                  .content = {}};
        packets::StructPayload<wire::PlaceMark>::append(
            {player.avatar().position(), player.avatar().yaw()}, place.content);
        return place;
    }

    /// The id of what a change made, if it made just one thing, or 0.
    [[nodiscard]] static std::uint64_t made_by(const inventory::InventoryChange& change) {
        const auto& put = change.edits.entries.put;
        const auto is_new = put.size() == 1 && static_cast<std::uint64_t>(put.front().id) == change.last_id;
        return is_new ? change.last_id : 0;
    }

private:
    using Rules = inventory::InventoryRules;

    template <typename Rule, typename... Given>
    Result run(Rule rule, const Given&... given) {
        return office_.run(by_, now_, rule, given...);
    }

    Office& office_;
    const land::People& people_;
    PersonId by_;
    land::Time now_;
};

}  // namespace vw::server
