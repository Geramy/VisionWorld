#include <VWClientCore/Ownership/LandBorders.hpp>

#include "../World/Cities.hpp"

#include <VWClientCore/Movement/IGround.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

class Flat : public IGround<Flat> {
public:
    Flat() = default;

private:
    friend IGround<Flat>;

    [[nodiscard]] GroundPoint do_at(float, float) const { return {.height = 3, .is_known = true}; }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
};

const Flat kFlat;
const wire::WorldPosition kOrigin = kCities.place(5, 7, {0.0F, 0.0F, 0.0F});
constexpr std::size_t kStepsPerSide = land::CityPlace::kSizeMetres / OutlineWalk::kStepMetres;

TEST(LandBordersTest, GoAroundTheWholeCityWhileItIsFree) {
    const LandNews free{.facts = {.city = kCities.at(5, 7)}};
    const auto steps = LandBorders::around(free, {}, kFlat, Scene{kOrigin});
    ASSERT_NE(steps, nullptr);
    EXPECT_EQ(steps->size(), 4 * kStepsPerSide);
}

TEST(LandBordersTest, GoAroundThePiecesToo) {
    const LandNews free{.facts = {.city = kCities.at(5, 7)}};
    const std::vector pieces{land::TileSet::rectangle({.x = 2, .z = 4}, 2, 2)};
    const auto steps = LandBorders::around(free, pieces, kFlat, Scene{kOrigin});
    ASSERT_NE(steps, nullptr);
    EXPECT_EQ(steps->size(), 4 * kStepsPerSide + 4 * 32 / OutlineWalk::kStepMetres);
}

TEST(LandBordersTest, AreUnknownForAParcelInAFarCity) {
    const LandNews far{.facts = {.city = kCities.at(5, 7), .area = AreaId{9}}};
    EXPECT_EQ(LandBorders::around(far, {}, kFlat, Scene{kOrigin}), nullptr);
}

}  // namespace
}  // namespace vw::client
