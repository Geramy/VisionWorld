#include "../Support/TestDatabase.hpp"

#include <VWShared/Land/CityGrid.hpp>
#include <VWStorage/Land/LandFormat.hpp>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <thread>

namespace vw::storage {
namespace {

namespace fs = std::filesystem;

class SchemaUpdateTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        fs::create_directory(folder_);
    }
    void TearDown() override {
        fs::remove_all(folder_);
        TestDatabase::TearDown();
    }

    void write(const std::string& name, const std::string& sql) const {
        std::ofstream{folder_ / name} << sql;
    }
    std::vector<std::string> update() const {
        Connection connection{address()};
        return SchemaUpdate{connection}.run(folder_);
    }
    [[nodiscard]] std::int64_t version() const {
        Connection connection{address()};
        return SchemaUpdate{connection}.version();
    }

    const fs::path folder_ = fs::temp_directory_path() / ("vw_schema_" + std::to_string(::getpid()));
};

TEST_F(SchemaUpdateTest, RunsEachFileOnce) {
    EXPECT_EQ(version(), 0);
    write("0001_a.sql", "CREATE TABLE a (n int); INSERT INTO a VALUES (1);");
    EXPECT_EQ(update(), std::vector<std::string>{"0001_a.sql"});
    EXPECT_TRUE(update().empty());
    write("0002_b.sql", "INSERT INTO a VALUES (2);");
    EXPECT_EQ(update(), std::vector<std::string>{"0002_b.sql"});
    EXPECT_EQ(count("SELECT count(*) FROM a"), 2);
    EXPECT_EQ(version(), 2);
}

TEST_F(SchemaUpdateTest, AFailedFileLeavesNothing) {
    write("0001_a.sql", "CREATE TABLE a (n int);");
    write("0002_b.sql", "CREATE TABLE b (n int); SELECT broken;");
    EXPECT_THROW(update(), DatabaseError);
    EXPECT_EQ(version(), 1);
    EXPECT_EQ(count("SELECT (to_regclass('b') IS NULL)::int"), 1);
    write("0002_b.sql", "CREATE TABLE b (n int);");
    EXPECT_EQ(update(), std::vector<std::string>{"0002_b.sql"});
}

TEST_F(SchemaUpdateTest, NoticesFilesThatCannotBeRight) {
    write("0001_a.sql", "CREATE TABLE a (n int);");
    update();
    write("0001_a.sql", "CREATE TABLE a (n bigint);");
    EXPECT_THROW(update(), std::runtime_error) << "changed after it ran";
    write("0001_a.sql", "CREATE TABLE a (n int);");
    write("0003_c.sql", "SELECT 1;");
    EXPECT_THROW(update(), std::runtime_error) << "the second is missing";
    fs::remove(folder_ / "0003_c.sql");
    write("more.sql", "SELECT 1;");
    EXPECT_THROW(update(), std::runtime_error) << "has no number";
}

TEST_F(SchemaUpdateTest, TheCitiesOfTheFlatWorldMoveToThePlanetSideBySide) {
    for (const auto& file : fs::directory_iterator{VW_MIGRATIONS}) {
        if (file.path().filename() < "0014") {
            fs::copy_file(file.path(), folder_ / file.path().filename());
        }
    }
    update();
    Connection connection{address()};
    connection.run_script(
        "INSERT INTO cities (city, x, z, name, founder, lowest_ground, highest_ground, highest_build) "
        "SELECT 100 * (x + 4) + z + 4, x, z, 'City', 1, 0, 0, 0 "
        "FROM generate_series(-4, 4) x, generate_series(-4, 4) z");
    SchemaUpdate{connection}.run(VW_MIGRATIONS);

    const auto rows = connection.run(
        "SELECT city, middle_x, middle_y, middle_z, ahead_x, ahead_y, ahead_z FROM cities ORDER BY city");
    ASSERT_EQ(rows.size(), 81);
    const land::CityGrid cities{LandFormat::city_place(rows, 40, 1)};
    const auto start = cities.at(0, 0);
    // 27.0539 degrees north and 40.103 west.
    EXPECT_NEAR(start.middle.up().y, 0.4548285, 1e-6);
    EXPECT_NEAR(start.middle.up().x / start.middle.up().z, -0.8421677, 1e-5);
    EXPECT_GT(start.frame().back().y, -1.0);
    EXPECT_LT(start.frame().back().y, 0.0) << "it looks north";
    for (int i = 0; i < rows.size(); ++i) {
        const auto city = rows.integer(i, 0);
        const auto moved = LandFormat::city_place(rows, i, 1);
        const auto expected = cities.at(static_cast<std::int32_t>(city / 100 - 4),
                                        static_cast<std::int32_t>(city % 100 - 4));
        EXPECT_TRUE(moved.is_valid());
        EXPECT_LT((moved.middle - expected.middle).length(), 0.001) << city;
        EXPECT_GT(moved.frame().back().dot(expected.frame().back()), 1.0 - 1e-12) << city;
    }
}

TEST_F(SchemaUpdateTest, TwoAtOnceDoNotCollide) {
    std::size_t other = 0;
    std::thread thread{[&] {
        Connection connection{address()};
        other = SchemaUpdate{connection}.run(VW_MIGRATIONS).size();
    }};
    Connection connection{address()};
    const auto mine = SchemaUpdate{connection}.run(VW_MIGRATIONS).size();
    thread.join();
    EXPECT_EQ(mine + other, static_cast<std::size_t>(SchemaUpdate::kVersion));
    EXPECT_EQ(version(), SchemaUpdate::kVersion);
}

}  // namespace
}  // namespace vw::storage
