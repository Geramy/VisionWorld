#include "../Support/TestDatabase.hpp"

#include <VWStorage/Mail/OrderShelf.hpp>
#include <VWStorage/Mail/PostgresMailStore.hpp>

#include <chrono>
#include <optional>

namespace vw::storage {
namespace {

constexpr PersonId kBob{2};
constexpr PersonId kCat{3};

using OrderedWhat = decltype(land::OperatorOrder::what);

class OrderShelfTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (!IsSkipped()) {
            make_tables();
            connection_.emplace(address());
            connection_->run("INSERT INTO people (person, is_suspended) "
                             "VALUES (2, false), (3, false)", {});
        }
    }

    std::optional<Connection> connection_;
};

TEST_F(OrderShelfTest, TheServerFindsOrdersUntilTheyAreDone) {
    OrderShelf shelf{*connection_};
    const land::Term for_a_while{.until = land::Time{std::chrono::hours{24}}};
    EXPECT_TRUE(shelf.place(land::SuspendPerson{kBob, for_a_while}));
    EXPECT_TRUE(shelf.place(land::SuspendPerson{kCat, land::Term{}}));
    EXPECT_FALSE(shelf.place(land::SuspendPerson{PersonId{9}, land::Term{}})) << "there is nobody";

    PostgresMailStore store{address()};
    const auto orders = store.orders();
    ASSERT_EQ(orders.size(), 2U);
    EXPECT_EQ(orders[0].what, (OrderedWhat{land::SuspendPerson{kBob, for_a_while}}));
    EXPECT_EQ(orders[1].what, (OrderedWhat{land::SuspendPerson{kCat, land::Term{}}}));
    store.finish(orders[0]);
    EXPECT_EQ(store.orders().size(), 1U);
}

TEST_F(OrderShelfTest, TheLastWordAboutAPersonCounts) {
    OrderShelf shelf{*connection_};
    EXPECT_TRUE(shelf.place(land::SuspendPerson{kBob, land::Term{}}));
    EXPECT_TRUE(shelf.place(land::SuspendPerson{kBob, std::nullopt}));
    EXPECT_TRUE(shelf.place(land::HideThings{kBob, true}));
    EXPECT_TRUE(shelf.place(land::HideThings{kBob, false}));
    const auto orders = shelf.all();
    ASSERT_EQ(orders.size(), 2U);
    EXPECT_EQ(orders[0].what, (OrderedWhat{land::SuspendPerson{kBob, std::nullopt}}));
    EXPECT_EQ(orders[1].what, (OrderedWhat{land::HideThings{kBob, false}}));
}

TEST_F(OrderShelfTest, OrdersAboutThingsAreKeptApartFromThoseAboutPeople) {
    connection_->run("INSERT INTO cities (city, middle_x, middle_y, middle_z, ahead_x, ahead_y, "
                     "ahead_z, name, founder, lowest_ground, highest_ground, highest_build) "
                     "VALUES (4, 1, 0, 0, 0, 1, 0, '', 2, 0, 0, 0)", {});
    connection_->run("INSERT INTO things VALUES (7, 4, 2, 0, 1, 1, 0, 0, 1, 1, 1, 0, 0, 0, "
                     "0, 0, 0, 1)", {});
    OrderShelf shelf{*connection_};
    EXPECT_TRUE(shelf.place(land::SuspendPerson{kBob, land::Term{}}));
    EXPECT_TRUE(shelf.place(land::TakeThing{ThingId{7}}));
    EXPECT_FALSE(shelf.place(land::TakeThing{ThingId{8}})) << "there is no such thing";
    EXPECT_FALSE(shelf.place(land::HideThings{PersonId{9}, true})) << "there is nobody";

    const auto orders = shelf.all();
    ASSERT_EQ(orders.size(), 2U);
    EXPECT_EQ(orders[1].what, (OrderedWhat{land::TakeThing{ThingId{7}}}));
    ASSERT_EQ(orders[0].id, orders[1].id) << "each table counts for itself";
    shelf.remove(orders[1]);
    ASSERT_EQ(shelf.all().size(), 1U);
    EXPECT_EQ(shelf.all().front(), orders[0]);
}

}  // namespace
}  // namespace vw::storage
