#include <VWPhysics/Bodies/SlotBook.hpp>

#include <gtest/gtest.h>

#include <map>
#include <random>

namespace vw::physics {
namespace {

TEST(SlotBookTest, RemembersLikeAMap) {
    std::mt19937 random{3};
    SlotBook book;
    std::map<std::uint32_t, std::uint32_t> expected;
    for (std::uint32_t i = 0; i < 20'000; ++i) {
        const auto body = static_cast<std::uint32_t>(random() % 700);
        if (expected.contains(body)) {
            book.remove(BodyId{body});
            expected.erase(body);
        } else {
            book.add(BodyId{body}, i);
            expected[body] = i;
        }
        const auto asked = static_cast<std::uint32_t>(random() % 700);
        const auto known = expected.find(asked);
        ASSERT_EQ(book.find(BodyId{asked}),
                  known == expected.end() ? SlotBook::kNone : known->second);
    }
}

}  // namespace
}  // namespace vw::physics
