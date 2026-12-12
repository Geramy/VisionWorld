#include <VWNexusNet/Identity/PersonKeyring.hpp>

#include <gtest/gtest.h>

#include <span>

namespace vw::nexus {
namespace {

struct Store {
    std::map<std::string, std::vector<std::uint8_t>> read_all() { return items; }
    void add(const std::string& name, std::span<const std::uint8_t> bytes) {
        ASSERT_TRUE(items.emplace(name, std::vector(bytes.begin(), bytes.end())).second);
    }

    std::map<std::string, std::vector<std::uint8_t>> items;
};

constexpr std::uint64_t kNow = 1'790'000'000'000;

TEST(PersonKeyringTest, KeepsThePersonWhenTheAppIsDeleted) {
    Store store;
    const auto person = PersonKeyring{store}.load_or_create(kNow);
    EXPECT_EQ(PersonKeyring{store}.load_or_create(kNow + 5), person);
    EXPECT_EQ(store.items.size(), 1U);
}

TEST(PersonKeyringTest, GoesBackToTheOldestWhenItArrivesLate) {
    Store first;
    const auto person = PersonKeyring{first}.load_or_create(kNow);
    Store second;
    EXPECT_NE(PersonKeyring{second}.load_or_create(kNow + 60'000), person);
    second.items.merge(first.items);
    EXPECT_EQ(PersonKeyring{second}.load_or_create(kNow + 90'000), person);
    EXPECT_EQ(second.items.size(), 2U);
}

TEST(PersonKeyringTest, BecomesThePersonOfATypedCode) {
    Store store;
    const auto before = PersonKeyring{store}.load_or_create(kNow);
    const auto person = PersonSecret::random();
    PersonKeyring{store}.restore(person);
    PersonKeyring{store}.restore(person);
    EXPECT_EQ(PersonKeyring{store}.load_or_create(kNow), person);
    EXPECT_EQ(store.items.size(), 2U);
    PersonKeyring{store}.restore(before);
    EXPECT_EQ(PersonKeyring{store}.load_or_create(kNow), before);

    Store empty;
    PersonKeyring{empty}.restore(person);
    EXPECT_EQ(PersonKeyring{empty}.load_or_create(kNow), person);
}

TEST(PersonKeyringTest, PassesOverWhatIsNoSecret) {
    Store store;
    store.items = {{"", std::vector<std::uint8_t>(16)},
                   {"0000000000001", std::vector<std::uint8_t>(15)},
                   {"000000000000x", std::vector<std::uint8_t>(16)},
                   {"99999999999999999999999", std::vector<std::uint8_t>(16)}};
    const auto person = PersonKeyring{store}.load_or_create(kNow);
    EXPECT_NE(person, PersonSecret{PersonSecret::Bytes{}});
    EXPECT_EQ(store.items.size(), 5U);
}

}  // namespace
}  // namespace vw::nexus
