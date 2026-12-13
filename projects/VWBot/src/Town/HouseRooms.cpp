#include <VWBot/Town/HouseRooms.hpp>

#include <array>
#include <cstdint>

namespace vw::bot {
namespace {

constexpr float kWall = HousePlan::kWall;
constexpr float kFloor = 0.03F;

Finish cloth(std::uint32_t color) {
    return {things::Material::Cloth, color};
}

}  // namespace

void HouseRooms::furnish(const Carpenter& here, const HousePlan& plan) {
    // In the corner that neither door nor stairs need: in front, on the side of the window.
    here.cylinder(Finish::kLamp, {0.0F, HousePlan::kRoom - 0.3F, 0.3F}, 0.34F, 0.26F);
    switch (plan.use) {
        case HousePlan::Use::Home: add_home(here, plan); break;
        case HousePlan::Use::Shop: add_shop(here, plan); break;
        case HousePlan::Use::Cafe: add_cafe(here, plan); break;
    }
    if (plan.has_upper_floor) {
        const auto upstairs = here.at({0.0F, HousePlan::kStorey - kFloor, 0.0F});
        const auto x = plan.window_x() * 1.35F;
        add_bed(upstairs.at({x, 0.0F, plan.deep / 2.0F - kWall - 1.1F}), plan.paint);
        upstairs.box(Finish::kDarkWood, {plan.door_x(), 0.45F, plan.deep / 2.0F - kWall - 0.3F}, {1.3F, 0.84F, 0.5F});
    }
}

void HouseRooms::add_home(const Carpenter& here, const HousePlan& plan) {
    const auto inner_x = plan.wide / 2.0F - kWall;
    const auto back = -plan.deep / 2.0F + kWall;
    const auto window = -plan.door_side();
    here.box(cloth(plan.paint), {window * 0.6F, kFloor + 0.01F, 0.3F}, {2.6F, 0.02F, 1.9F});
    add_table(here.at({plan.window_x(), 0.0F, plan.deep * 0.2F}), 2);
    // A fireplace on the wall without a door.
    const auto hearth = here.at({window * (inner_x - 0.22F), 0.0F, -plan.deep * 0.14F});
    if (!plan.has_upper_floor) {
        hearth.box(Finish::kPlinth, {0.0F, 0.65F, 0.0F}, {0.44F, 1.3F, 1.3F});
        hearth.box(Finish::kIron, {0.0F, 0.42F, 0.0F}, {0.48F, 0.7F, 0.8F});
        hearth.box({things::Material::Glass, 0xF0'78'2A}, {0.0F, 0.16F, 0.0F}, {0.56F, 0.16F, 0.5F});
        add_bed(here.at({plan.door_x() * 1.1F, 0.0F, back + 1.05F}), plan.roof);
    }
}

void HouseRooms::add_shelf(const Carpenter& here, const HousePlan& plan) {
    const auto inner_x = plan.wide / 2.0F - kWall;
    const auto shelf = here.at({-plan.door_side() * inner_x * 0.5F, 0.0F, -plan.deep / 2.0F + kWall + 0.17F});
    shelf.box(Finish::kDarkWood, {0.0F, 0.95F, 0.0F}, {1.5F, 1.9F, 0.34F});
    shelf.box(cloth(0xC8'4B'31), {-0.1F, 0.9F, 0.04F}, {1.1F, 0.28F, 0.32F});
    shelf.box(cloth(0x4B'6F'A8), {0.1F, 1.5F, 0.04F}, {1.1F, 0.28F, 0.32F});
}

void HouseRooms::add_shop(const Carpenter& here, const HousePlan& plan) {
    const auto inner_x = plan.wide / 2.0F - kWall;
    const auto window = -plan.door_side();
    here.box(Finish::kLightWood, {window * inner_x * 0.45F, 0.5F, 0.1F}, {2.2F, 0.95F, 0.6F});
    const auto shelf = here.at({window * (inner_x - 0.2F), 0.0F, plan.deep * 0.05F});
    for (const auto y : {0.5F, 1.0F}) {
        shelf.box(Finish::kDarkWood, {0.0F, y, 1.5F}, {0.36F, 0.05F, 1.8F});
    }
    constexpr std::array<std::uint32_t, 4> kGoods{0xC8'4B'31, 0xE0'A9'3B, 0x5B'8E'4A, 0x4B'6F'A8};
    for (std::size_t i = 0; i < kGoods.size(); ++i) {
        const auto along = 0.9F + static_cast<float>(i) * 0.4F;
        shelf.cylinder({things::Material::Stone, kGoods[i]}, {0.0F, (i % 2 == 0 ? 0.5F : 1.0F) + 0.17F, along}, 0.24F, 0.28F);
    }
}

void HouseRooms::add_cafe(const Carpenter& here, const HousePlan& plan) {
    const auto inner_x = plan.wide / 2.0F - kWall;
    const auto window = -plan.door_side();
    here.box(Finish::kDarkWood, {window * (inner_x - 1.2F), 0.55F, -plan.deep * 0.08F}, {2.4F, 1.05F, 0.55F});
    here.box({things::Material::Metal, 0xFF'FF'FF}, {window * (inner_x - 0.6F), 1.28F, -plan.deep * 0.08F}, {0.6F, 0.42F, 0.4F});
    add_table(here.at({plan.window_x(), 0.0F, plan.deep * 0.24F}), 2);
}

void HouseRooms::add_bed(const Carpenter& here, std::uint32_t blanket) {
    here.box(Finish::kDarkWood, {0.0F, 0.2F, 0.0F}, {1.5F, 0.34F, 2.1F});
    here.box(Finish::kLinen, {0.0F, 0.45F, -0.72F}, {1.42F, 0.2F, 0.6F});
    here.box(cloth(blanket), {0.0F, 0.44F, 0.3F}, {1.46F, 0.18F, 1.44F});
}

void HouseRooms::add_table(const Carpenter& here, int stools) {
    here.cylinder(Finish::kDarkWood, {0.0F, 0.38F, 0.0F}, 0.16F, 0.7F);
    here.cylinder(Finish::kLightWood, {0.0F, 0.75F, 0.0F}, 1.0F, 0.06F);
    for (int i = 0; i < stools; ++i) {
        here.cylinder(Finish::kLightWood, {i == 0 ? -0.78F : 0.78F, 0.25F, 0.1F}, 0.36F, 0.45F);
    }
}

}  // namespace vw::bot
