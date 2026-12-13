#include "../Support/TestDatabase.hpp"

#include <VWStorage/Mail/OrderShelf.hpp>
#include <VWStorage/Mail/PostgresMailStore.hpp>

#include <chrono>
#include <optional>

namespace vw::storage {
namespace {

constexpr PersonId kBob{2};
constexpr PersonId kCat{3};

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
    EXPECT_TRUE(shelf.place(kBob, for_a_while));
    EXPECT_TRUE(shelf.place(kCat, land::Term{}));
    EXPECT_FALSE(shelf.place(PersonId{9}, land::Term{})) << "there is nobody";

    PostgresMailStore store{address()};
    const auto orders = store.orders();
    ASSERT_EQ(orders.size(), 2U);
    EXPECT_EQ(orders[0].person, kBob);
    EXPECT_EQ(orders[0].term, for_a_while);
    EXPECT_EQ(orders[1].term, land::Term{});
    store.finish(orders[0]);
    EXPECT_EQ(store.orders().size(), 1U);
}

TEST_F(OrderShelfTest, TheLastWordAboutAPersonCounts) {
    OrderShelf shelf{*connection_};
    EXPECT_TRUE(shelf.place(kBob, land::Term{}));
    EXPECT_TRUE(shelf.place(kBob, std::nullopt));
    const auto orders = shelf.all();
    ASSERT_EQ(orders.size(), 1U);
    EXPECT_FALSE(orders.front().term);
}

}  // namespace
}  // namespace vw::storage
