#include <VWLand/Mail/MemoryMailStore.hpp>

#include <gtest/gtest.h>

namespace vw::land {
namespace {

using Keeping = MemoryMailStore::Keeping;

constexpr PersonId kAnn{1};
constexpr PersonId kBob{2};
constexpr PersonId kCat{3};

Letter letter(std::uint64_t id, const chat::Audience& audience, std::vector<PersonId> readers,
              std::int64_t at = 100) {
    return {.message = {.id = MessageId{id}, .audience = audience, .from = kAnn, .name = "Ann",
                        .sent_at_ms = at, .text = "Hello"},
            .readers = std::move(readers)};
}

TEST(MemoryMailStoreTest, KeepsAMessageForEachReaderUntilTheyHaveIt) {
    MemoryMailStore store;
    const auto first = letter(1, GroupId{4}, {kBob, kCat});
    EXPECT_EQ(store.keep(first), Keeping::Kept);
    EXPECT_EQ(store.keep(letter(2, GroupId{4}, {kBob, kCat})), Keeping::Kept);
    ASSERT_EQ(store.waiting_for(kBob)->size(), 2U);
    EXPECT_EQ(store.waiting_for(kBob)->front().message, first.message);
    store.forget(kBob, MessageId{1});
    EXPECT_EQ(store.waiting_for(kBob)->size(), 1U);
    EXPECT_EQ(store.waiting_for(kCat)->size(), 2U);
    EXPECT_TRUE(store.waiting_for(kAnn)->empty());
}

TEST(MemoryMailStoreTest, TellsTheWriterWhatAFriendNeverRead) {
    MemoryMailStore store;
    EXPECT_EQ(store.keep(letter(1, kAnn, {kBob}, 100)), Keeping::Kept);
    EXPECT_EQ(store.keep(letter(2, GroupId{4}, {kBob}, 100)), Keeping::Kept);
    EXPECT_EQ(store.keep(letter(3, kAnn, {kBob}, 200)), Keeping::Kept);
    store.expire(150, 1'000);
    EXPECT_EQ(store.waiting_for(kBob)->size(), 1U);
    const auto notices = *store.waiting_for(kAnn);
    ASSERT_EQ(notices.size(), 1U);
    EXPECT_TRUE(notices.front().is_notice);
    EXPECT_EQ(notices.front().message.id, MessageId{1});
    EXPECT_EQ(notices.front().message.audience, chat::Audience{kBob});
    EXPECT_EQ(notices.front().message.sent_at_ms, 100);
    EXPECT_TRUE(notices.front().message.text.empty());
    store.forget(kBob, MessageId{3});
    store.expire(1'001, 2'000);
    EXPECT_TRUE(store.waiting_for(kAnn)->empty()) << "there are no notices about notices";
}

TEST(MemoryMailStoreTest, NobodysBoxGrowsWithoutEnd) {
    MemoryMailStore store;
    for (std::uint64_t id = 1; id <= MemoryMailStore::kMostWaiting; ++id) {
        ASSERT_EQ(store.keep(letter(id, kAnn, {kBob})), Keeping::Kept);
    }
    EXPECT_EQ(store.keep(letter(9'999, kAnn, {kBob})), Keeping::Full);
    EXPECT_EQ(store.keep(letter(9'998, GroupId{4}, {kBob, kCat})), Keeping::Kept);
    EXPECT_EQ(store.waiting_for(kBob)->size(), MemoryMailStore::kMostWaiting);
    EXPECT_EQ(store.waiting_for(kCat)->size(), 1U);
}

}  // namespace
}  // namespace vw::land
