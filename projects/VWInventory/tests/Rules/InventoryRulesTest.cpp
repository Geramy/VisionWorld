#include "../Support/InventoryFixture.hpp"

#include <limits>

namespace vw::inventory {
namespace {

using land::Refusal;
using Ids = std::vector<EntryId>;
using Rules = InventoryRules;

class InventoryRulesTest : public InventoryFixture {};

TEST_F(InventoryRulesTest, KeepsWhatPeopleMake) {
    const auto house = folder("House", EntryId{1});
    const auto list = note("List", house);
    EXPECT_EQ(way_to(list), "Things/House/List");
    EXPECT_EQ(at(list).maker, kAnn);
    EXPECT_EQ(at(list).made_at, kNow);
    EXPECT_EQ(at(list).allowed, Rights::all());
    EXPECT_EQ(at(list).content, ContentHash::of(text("Words")));
    ASSERT_EQ(last_.contents.size(), 1U);
    EXPECT_EQ(last_.contents.front().bytes, text("Words"));

    now_ += std::chrono::seconds{9};
    ASSERT_EQ(run(&Rules::write, list, text("Other words")), std::nullopt);
    EXPECT_EQ(at(list).content, ContentHash::of(text("Other words")));
    EXPECT_EQ(at(list).changed_at, now_);
    EXPECT_EQ(at(list).made_at, kNow);
    ASSERT_EQ(run(&Rules::keep, EntryId{6}, EntryKind::Place, "Beach", place(1'440'003)), std::nullopt);
}

TEST_F(InventoryRulesTest, RefusesBadNamesAndContents) {
    const std::string long_name(65, 'a');
    for (const auto& name : {std::string{}, std::string{" x"}, std::string{"a\nb"}, long_name}) {
        EXPECT_EQ(run(&Rules::make_folder, kTop, name), Refusal::BadName) << name;
        EXPECT_EQ(run(&Rules::rename, folder("Good"), name), Refusal::BadName) << name;
    }
    const auto keep = [&](EntryKind kind, const ByteBuffer& content) {
        return run(&Rules::keep, kTop, kind, "Name", content);
    };
    EXPECT_EQ(keep(EntryKind::Note, text(std::string(4097, 'a'))), Refusal::BadContent);
    EXPECT_EQ(keep(EntryKind::Note, text(std::string(4096, 'a'))), std::nullopt);
    EXPECT_EQ(keep(EntryKind::Note, text("\xFF")), Refusal::BadContent);
    EXPECT_EQ(keep(EntryKind::Place, text("somewhere")), Refusal::BadContent);
    EXPECT_EQ(keep(EntryKind::Place, place(1)), Refusal::BadContent);
    EXPECT_EQ(keep(EntryKind::Place, place(1'440'003, std::numeric_limits<float>::quiet_NaN())),
              Refusal::BadContent);
    EXPECT_EQ(keep(EntryKind::Thing, {}), Refusal::BadContent) << "only an import makes things";
    EXPECT_EQ(keep(EntryKind::Folder, {}), Refusal::BadContent);
}

TEST_F(InventoryRulesTest, MovesSeveralAtOnce) {
    const auto from = folder("From");
    const auto inner = folder("Inner", from);
    const auto one = note("One", from);
    const auto two = note("Two", inner);
    const auto to = folder("To");
    ASSERT_EQ(run(&Rules::move, Ids{one, inner, two, one}, to), std::nullopt);
    EXPECT_EQ(way_to(one), "To/One");
    EXPECT_EQ(way_to(two), "To/Inner/Two") << "goes along with its folder";
    EXPECT_TRUE(tree_.children_of(from).empty());
}

TEST_F(InventoryRulesTest, AFolderNeverGoesIntoItself) {
    const auto outer = folder("Outer");
    const auto middle = folder("Middle", outer);
    const auto inner = folder("Inner", middle);
    for (const auto to : {outer, middle, inner}) {
        EXPECT_EQ(run(&Rules::move, Ids{outer}, to), Refusal::IntoItself);
        EXPECT_EQ(run(&Rules::copy, Ids{outer}, to), Refusal::IntoItself);
    }
    EXPECT_EQ(way_to(inner), "Outer/Middle/Inner");
    ASSERT_EQ(run(&Rules::move, Ids{inner}, kTop), std::nullopt);
    ASSERT_EQ(run(&Rules::move, Ids{outer}, inner), std::nullopt);
    EXPECT_EQ(way_to(middle), "Inner/Outer/Middle");
}

TEST_F(InventoryRulesTest, RefusesWhatIsNotThereOrNotAFolder) {
    const auto list = note("List");
    const EntryId unknown{12'345};
    EXPECT_EQ(run(&Rules::move, Ids{list, unknown}, kTop), Refusal::NoSuchEntry);
    EXPECT_EQ(run(&Rules::move, Ids{}, kTop), Refusal::NoSuchEntry);
    EXPECT_EQ(run(&Rules::move, Ids{list}, unknown), Refusal::NoSuchEntry);
    EXPECT_EQ(run(&Rules::make_folder, list, "Inside a note"), Refusal::NoSuchEntry);
    EXPECT_EQ(run(&Rules::write, folder("Folder"), text("x")), Refusal::NoSuchEntry);
    EXPECT_EQ(run(&Rules::move, Ids(501, list), kTop), Refusal::TooMany);
}

TEST_F(InventoryRulesTest, TheFirstFoldersStayAsTheyAre) {
    for (const auto id : {kTop, kNotes, kTrash}) {
        EXPECT_EQ(run(&Rules::rename, id, "Mine"), Refusal::HomeFolder);
        EXPECT_EQ(run(&Rules::move, Ids{id}, EntryId{1}), Refusal::HomeFolder);
        EXPECT_EQ(run(&Rules::copy, Ids{id}, EntryId{1}), Refusal::HomeFolder);
        EXPECT_EQ(run(&Rules::throw_away, Ids{id}), Refusal::HomeFolder);
    }
}

TEST_F(InventoryRulesTest, HoldsTheLimits) {
    limits_ = {.most_entries = 5, .most_depth = 3};
    const auto one = folder("1");
    const auto two = folder("2", one);
    const auto three = folder("3", two);
    EXPECT_EQ(run(&Rules::make_folder, three, "4"), Refusal::TooDeep);
    const auto deep = note("Deepest", three);
    const auto other = folder("Other");
    EXPECT_EQ(run(&Rules::move, Ids{one}, other), Refusal::TooDeep);
    EXPECT_EQ(run(&Rules::make_folder, kTop, "Sixth"), Refusal::TooMany);
    EXPECT_EQ(run(&Rules::copy, Ids{deep}, kTop), Refusal::TooMany);
    EXPECT_EQ(tree_.size(), 5U);
}

}  // namespace
}  // namespace vw::inventory
