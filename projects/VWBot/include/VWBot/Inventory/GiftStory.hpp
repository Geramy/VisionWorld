#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>
#include <VWShared/Inventory/InventoryLook.hpp>
#include <VWShared/Inventory/InventoryRequest.hpp>

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vw::bot {

/// How Bob gives Ann a note. Both must have entered the world and be friends, as in
/// FriendStory.
template <typename Transport>
class GiftStory {
public:
    using Client = client::WorldClient<Transport>;

    GiftStory(Client& ann, Client& bob, typename Storyteller<Transport>::LetTimePass let_time_pass)
        : ann_(ann), bob_(bob), story_(std::move(let_time_pass)) {}

    /// Ann is asked whether she takes it. Returns what went wrong.
    [[nodiscard]] std::vector<std::string> give() {
        ByteBuffer text;
        for (const char letter : std::string_view{"Roses are red"}) {
            text.push_back(static_cast<std::byte>(letter));
        }
        const inventory::EntryId poem{story_.ask(
            bob_,
            inventory::KeepItem{kNotes, inventory::EntryKind::Note, kName, std::move(text)},
            "writing a poem")};
        story_.ask(bob_,
                   inventory::GiveEntries{{poem}, Storyteller<Transport>::person_of(ann_)},
                   "giving it to Ann");
        return verify_given();
    }

    /// Returns what is not as `give` left it.
    [[nodiscard]] std::vector<std::string> verify_given() {
        expect_gift();
        return story_.take_problems();
    }

    /// Ann says yes, and has a copy. Returns what went wrong.
    [[nodiscard]] std::vector<std::string> take() {
        expect_gift();
        const auto gifts = ann_.known().inventory.view().gifts;
        if (gifts.empty()) {
            return story_.take_problems();
        }
        story_.ask(ann_, inventory::AnswerGift{gifts.front().id, true}, "taking the gift");
        story_.expect("Ann is asked no more",
                      [&] { return ann_.known().inventory.view().gifts.empty(); });
        expect_poem(ann_, "Bob", "Ann has the poem, and it says that Bob made it");
        expect_poem(bob_, "", "Bob still has the poem");
        return story_.take_problems();
    }

private:
    static constexpr auto kNotes =
        inventory::HomeFolders::for_kind(inventory::EntryKind::Note);
    static constexpr const char* kName = "A poem";

    void expect_gift() {
        // As the app does when it arrives. Nobody else hears about their gifts.
        ann_.ask(inventory::InventoryLook{inventory::LookAway{}});
        story_.expect("Ann is asked about a poem from Bob", [&] {
            const auto gifts = ann_.known().inventory.view().gifts;
            return gifts.size() == 1 && gifts[0].name == kName && gifts[0].giver_name == "Bob";
        });
    }

    void expect_poem(Client& who, const std::string& maker, const std::string& what) {
        who.ask(inventory::InventoryLook{inventory::OpenFolder{kNotes}});
        story_.expect(what, [&] {
            const auto entries = who.known().inventory.view().entries;
            return std::ranges::any_of(entries, [&](const inventory::ShownEntry& one) {
                return one.entry.name == kName && one.maker == maker;
            });
        });
    }

    Client& ann_;
    Client& bob_;
    Storyteller<Transport> story_;
};

}  // namespace vw::bot
