#include "../Support/TestDatabase.hpp"

#include <VWShared/Core/Ids.hpp>
#include <VWStorage/Postgres/Transaction.hpp>

#include <algorithm>
#include <limits>

namespace vw::storage {
namespace {

using Kind = DatabaseError::Kind;

class ConnectionTest : public TestDatabase {};

TEST(DatabaseErrorTest, TellsWhatMayWorkLater) {
    EXPECT_EQ(DatabaseError::kind_of(""), Kind::TryAgain);
    for (const auto* state : {"08006", "57P01", "53100", "53300", "40001", "40P01", "55P03", "57014"}) {
        EXPECT_EQ(DatabaseError::kind_of(state), Kind::TryAgain) << state;
    }
    EXPECT_EQ(DatabaseError::kind_of("23505"), Kind::Overtaken);
    for (const auto* state : {"42601", "42P01", "22003", "23514", "28P01"}) {
        EXPECT_EQ(DatabaseError::kind_of(state), Kind::Refused) << state;
    }
}

TEST_F(ConnectionTest, ValuesComeBackAsTheyWere) {
    Connection connection{address()};
    const auto low = std::numeric_limits<std::int64_t>::min();
    const std::string text = "'; DROP TABLE people; -- \xE2\x82\xAC";
    const ByteBuffer bytes{std::byte{0}, std::byte{0xFF}, std::byte{0}};
    const auto rows = connection.run(
        "SELECT $1::bigint, $2::bigint, $3::text, $4::bytea, $5::real, $6::boolean, $7::bigint, "
        "$8::smallint, $9::bigint[] = ARRAY[1, NULL, -3]::bigint[]",
        Parameters{low, AreaId{~std::uint64_t{0}}, text, std::optional{bytes}, 0.1F, true,
                   std::optional<std::int64_t>{}, -5,
                   std::vector<std::optional<std::int64_t>>{1, std::nullopt, -3}});
    ASSERT_EQ(rows.size(), 1);
    EXPECT_EQ(rows.integer(0, 0), low);
    EXPECT_EQ(rows.id<AreaId>(0, 1), AreaId{~std::uint64_t{0}});
    EXPECT_EQ(rows.text(0, 2), text);
    EXPECT_TRUE(std::ranges::equal(rows.bytes(0, 3), bytes));
    EXPECT_EQ(rows.real(0, 4), 0.1F);
    EXPECT_TRUE(rows.boolean(0, 5));
    EXPECT_TRUE(rows.is_null(0, 6));
    EXPECT_EQ(rows.integer(0, 7), -5);
    EXPECT_TRUE(rows.boolean(0, 8));
}

TEST_F(ConnectionTest, GoesOnAfterAnError) {
    Connection connection{address()};
    try {
        connection.run("SELECT 1 FROM nowhere");
        FAIL();
    } catch (const DatabaseError& error) {
        EXPECT_EQ(error.kind(), Kind::Refused);
    }
    EXPECT_EQ(connection.run("SELECT 7").integer(0, 0), 7);
}

TEST_F(ConnectionTest, AnUnfinishedTransactionLeavesNothing) {
    Connection connection{address()};
    connection.run("CREATE TABLE t (n integer)");
    {
        Transaction transaction{connection};
        EXPECT_EQ(connection.run("INSERT INTO t VALUES (1), (2)").changed(), 2);
    }
    EXPECT_EQ(connection.run("SELECT count(*) FROM t").integer(0, 0), 0);
}

TEST(ConnectionFailureTest, NobodyThereMayWorkLaterAndShowsNoPassword) {
    try {
        Connection connection{DatabaseAddress{"host=127.0.0.1 port=1 password=hunter2"}};
        FAIL();
    } catch (const DatabaseError& error) {
        EXPECT_EQ(error.kind(), Kind::TryAgain);
        EXPECT_EQ(std::string{error.what()}.find("hunter2"), std::string::npos);
    }
}

}  // namespace
}  // namespace vw::storage
