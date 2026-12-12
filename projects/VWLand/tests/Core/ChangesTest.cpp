#include <VWLand/Core/IdSource.hpp>
#include <VWLand/Core/Shelf.hpp>

#include <gtest/gtest.h>

namespace vw::land {
namespace {

enum class Id : std::uint64_t {};

struct Thing {
    using Key = Id;
    [[nodiscard]] Id key() const { return id; }

    Id id{};
    int value = 0;
};

TEST(ChangesTest, TheLaterOneWins) {
    Changes<Thing> changes{.put = {{Id{1}, 10}, {Id{2}, 20}}, .gone = {Id{3}, Id{4}}};
    changes.append({.put = {{Id{3}, 33}, {Id{1}, 11}}, .gone = {Id{2}}});

    Shelf<Thing> shelf;
    shelf.apply({.put = {{Id{2}, 2}, {Id{3}, 3}}, .gone = {}});
    shelf.apply(changes);
    EXPECT_EQ(shelf.size(), 2U);
    EXPECT_EQ(shelf.find(Id{1})->value, 11);
    EXPECT_FALSE(shelf.contains(Id{2}));
    EXPECT_EQ(shelf.find(Id{3})->value, 33);
}

TEST(IdSourceTest, ServersNeverShareAnId) {
    IdSource first{1};
    IdSource second{2};
    EXPECT_NE(first.take<Id>(), second.take<Id>());

    IdSource restarted{1};
    restarted.continue_after(first.last());
    EXPECT_GT(restarted.take<Id>(), Id{first.last()});
}

}  // namespace
}  // namespace vw::land
