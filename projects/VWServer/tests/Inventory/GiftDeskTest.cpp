#include "InventoryHall.hpp"

namespace vw::server {
namespace {

using namespace inventory;
using land::Refusal;

class GiftDeskTest : public InventoryHall {
protected:
    /// Through the ownership desk, which keeps friendships.
    void befriend() {
        for (const auto& [one, other] : {std::pair{kAnn, kBob}, std::pair{kBob, kAnn}}) {
            static_cast<void>(desk_->ask(
                one, packets::VWFriendRequestPacket{++asked_, land::AskFriend{person(other)}},
                now_));
            LandTown::step();
        }
        ASSERT_TRUE(people().are_friends(person(kAnn), person(kBob)));
    }

private:
    std::uint32_t asked_ = 5'000;
};

TEST_F(GiftDeskTest, AFriendIsAskedAndTakesIt) {
    befriend();
    look(kBob, LookAway{});
    const auto note = make(kAnn, KeepItem{kNotes, EntryKind::Note, "List", text("Milk")});
    EXPECT_EQ(ask(kAnn, GiveEntries{{note}, person(kBob)}).refusal(), std::nullopt);
    ASSERT_EQ(heard(kBob).gifts.size(), 1U) << "also when the page is closed";
    const auto gift = heard(kBob).gifts.front();
    EXPECT_EQ(gift.name, "List");
    EXPECT_EQ(gift.kind, EntryKind::Note);
    EXPECT_EQ(gift.giver, person(kAnn));
    EXPECT_TRUE(heard(kAnn).gifts.empty());

    look(kBob, OpenFolder{kNotes});
    EXPECT_TRUE(screen(kBob).entries.empty()) << "nothing comes without a yes";
    EXPECT_EQ(ask(kAnn, AnswerGift{gift.id, true}).refusal(), Refusal::NoSuchEntry);
    EXPECT_EQ(ask(kBob, AnswerGift{gift.id, true}).refusal(), std::nullopt);
    EXPECT_EQ(screen(kBob).names(), Names{"List"});
    EXPECT_TRUE(heard(kBob).gifts.empty());
    EXPECT_EQ(ask(kBob, AnswerGift{gift.id, true}).refusal(), Refusal::NoSuchEntry) << "once";
}

TEST_F(GiftDeskTest, OnlyFriendsCanBeGivenThings) {
    look(kBob, LookAway{});
    const auto note = make(kAnn, KeepItem{kNotes, EntryKind::Note, "List", text("Milk")});
    EXPECT_EQ(ask(kAnn, GiveEntries{{note}, person(kBob)}).refusal(), Refusal::NoSuchPerson);
    EXPECT_TRUE(heard(kBob).gifts.empty());
}

}  // namespace
}  // namespace vw::server
