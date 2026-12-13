#include <VWServer/App/PlanetOptions.hpp>

#include "../../../VWNature/tests/Planet/SmallPlan.hpp"

#include <VWNature/Planet/PlanFile.hpp>
#include <VWNature/Planet/Places.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace vw::server {
namespace {

class PlanetOptionsTest : public testing::Test {
protected:
    PlanetOptionsTest() { std::filesystem::create_directories(directory_); }
    ~PlanetOptionsTest() override { std::filesystem::remove_all(directory_); }

    void write(const char* name, const std::string& content) const {
        std::ofstream{directory_ / name, std::ios::binary} << content;
    }
    [[nodiscard]] PlanetOptions read() const {
        const auto path = directory_.string();
        const std::vector<const char*> arguments{"--planet", path.c_str()};
        return PlanetOptions::from({arguments, {"planet"}});
    }

    [[nodiscard]] static PlanetOptions arriving(const char* east) {
        const std::vector<const char*> arguments{"--arrive-east", east};
        return PlanetOptions::from({arguments, {"planet", "arrive-east"}});
    }

    /// The tests run at the same time.
    std::filesystem::path directory_ =
        std::filesystem::path{testing::TempDir()} /
        (std::string{"vw_planet_"} + testing::UnitTest::GetInstance()->current_test_info()->name());
};

TEST_F(PlanetOptionsTest, IsASmoothBallWhenNobodyNamesAPlanet) {
    const auto options = PlanetOptions::from({{}, {"planet"}});
    EXPECT_EQ(options.start, WorldRules{}.spawn);
    EXPECT_EQ(options.land.ground_at(options.start), nature::LandMaker::kLevelMetres);
}

TEST_F(PlanetOptionsTest, ReadsThePlanAndTheFirstStart) {
    const auto plan = nature::PlanFile::write(nature::SmallPlan::make());
    write("planet.plan", {reinterpret_cast<const char*>(plan.data()), plan.size()});
    write("places.txt", "continent\tBig\t1\t2\nstart\tShore\t27\t-40\nstart\tBay\t25\t-22\n");
    const auto options = read();
    const auto shore = nature::Places::direction_at(27, -40);
    EXPECT_EQ(options.start, position_of(globe::Place::above(shore, 0.0)));
    // From far above, as that is known at once.
    const auto piece = globe::PieceId::containing(shore, 4);
    EXPECT_FALSE(std::ranges::equal(options.land.tile(piece).heights(), nature::LandMaker{}.tile(piece).heights()));
}

TEST_F(PlanetOptionsTest, SaysWhenSomethingIsMissing) {
    EXPECT_THROW(static_cast<void>(read()), std::runtime_error);
    write("planet.plan", "this is no plan");
    write("places.txt", "start\tShore\t27\t-40\n");
    EXPECT_THROW(static_cast<void>(read()), std::runtime_error);
}

TEST_F(PlanetOptionsTest, PeopleMayArriveEastOfTheStartWhichStays) {
    const auto options = arriving("631");
    ASSERT_TRUE(options.arrival);
    EXPECT_EQ(options.start, PlanetOptions{}.start);
    const auto way = offset_between(options.start, *options.arrival);
    EXPECT_NEAR(way.x(), 631.0F, 0.1F);
    EXPECT_NEAR(way.z(), 0.0F, 0.1F);
    EXPECT_FALSE(arriving("0").arrival);
    EXPECT_TRUE(arriving("10000").arrival);
    for (const auto* wrong : {"10001", "-5", "70000", "far"}) {
        EXPECT_THROW(static_cast<void>(arriving(wrong)), std::invalid_argument) << wrong;
    }
}

}  // namespace
}  // namespace vw::server
