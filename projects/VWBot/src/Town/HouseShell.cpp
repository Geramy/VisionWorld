#include <VWBot/Town/HouseShell.hpp>

#include <cmath>
#include <numbers>

namespace vw::bot {
namespace {

constexpr auto kQuarter = std::numbers::pi_v<float> / 2.0F;
constexpr float kWall = HousePlan::kWall;

/// The open window beside the door.
constexpr float kOpenWide = 1.5F;
constexpr float kOpenLow = 0.95F;
constexpr float kOpenHigh = 2.15F;

/// A pane that goes through the wall, so that both sides have it. The spot is the middle of the
/// wall at the middle of the window.
void add_pane(const Carpenter& here, float wide = 1.0F, float high = 1.15F) {
    here.box(Finish::kTrim, {}, {wide + 0.2F, high + 0.2F, kWall + 0.06F});
    here.box(Finish::kGlass, {}, {wide, high, kWall + 0.1F});
}

/// One smooth board that people walk up on, with steps to see below it. Nothing may lie on the board: whoever
/// meets the upright side of a step from above stands on nothing for a moment, and falls.
/// Upwards is +z, and the spot is the middle of the board.
void add_stairs(const Carpenter& here, float wide, float run) {
    constexpr float kThick = 0.1F;
    constexpr int kSteps = 6;
    constexpr float kRise = HousePlan::kStorey;
    const auto slope = std::atan2(kRise, run);
    const auto turn = Carpenter::about_x(-slope);
    here.box(Finish::kLightWood, turn.turn({0.0F, -kThick / 2.0F, 0.0F}), {wide, kThick, std::hypot(kRise, run)}, turn);
    const auto deep = run / static_cast<float>(kSteps);
    const auto high = kRise / static_cast<float>(kSteps);
    for (int i = 0; i < kSteps; ++i) {
        const auto along = (static_cast<float>(i) + 0.5F) / static_cast<float>(kSteps) - 0.5F;
        // The corner at the back touches the board from below.
        here.box(Finish::kDarkWood, {0.0F, along * kRise - high - 0.04F, along * run}, {wide - 0.1F, high, deep});
    }
}

}  // namespace

void HouseShell::build(const Carpenter& here, const HousePlan& plan, float foundation) {
    const auto high = plan.wall_height();
    const Finish walls{things::Material::Stone, plan.walls};
    here.box(Finish::kPlinth, {0.0F, -foundation / 2.0F, 0.0F}, {plan.wide + 0.3F, foundation, plan.deep + 0.3F});
    here.box(Finish::kBoards, {0.0F, 0.015F, 0.0F}, {plan.wide - 2.0F * kWall, 0.03F, plan.deep - 2.0F * kWall});
    here.box(walls, {0.0F, high / 2.0F, (kWall - plan.deep) / 2.0F}, {plan.wide, high, kWall});
    for (const auto side : {-1.0F, 1.0F}) {
        here.box(walls, {side * (plan.wide - kWall) / 2.0F, high / 2.0F, 0.0F}, {kWall, high, plan.deep - 2.0F * kWall});
    }
    build_front(here, plan);
    build_windows(here, plan);
    if (plan.has_upper_floor) {
        build_upper_floor(here, plan);
    }
    build_roof(here, plan);
}

void HouseShell::build_front(const Carpenter& here, const HousePlan& plan) {
    const Finish walls{things::Material::Stone, plan.walls};
    const Finish paint{things::Material::Wood, plan.paint};
    const auto high = plan.wall_height();
    const auto front = here.at({0.0F, 0.0F, (plan.deep - kWall) / 2.0F});
    const auto piece = [&](float from_x, float to_x, float from_y, float to_y) {
        front.box(walls, {(from_x + to_x) / 2.0F, (from_y + to_y) / 2.0F, 0.0F}, {to_x - from_x, to_y - from_y, kWall});
    };
    struct Opening {
        float middle;
        float half;
        float low;
        float high;
    };
    const Opening door{plan.door_x(), kDoorWide / 2.0F, 0.0F, kDoorHigh};
    const Opening window{plan.window_x(), kOpenWide / 2.0F, kOpenLow, kOpenHigh};
    const auto& left = plan.is_mirrored ? window : door;
    const auto& right = plan.is_mirrored ? door : window;
    piece(-plan.wide / 2.0F, left.middle - left.half, 0.0F, high);
    piece(left.middle + left.half, right.middle - right.half, 0.0F, high);
    piece(right.middle + right.half, plan.wide / 2.0F, 0.0F, high);
    piece(door.middle - door.half, door.middle + door.half, door.high, high);
    piece(window.middle - window.half, window.middle + window.half, 0.0F, window.low);
    piece(window.middle - window.half, window.middle + window.half, window.high, high);

    const auto middle_y = (kOpenLow + kOpenHigh) / 2.0F;
    front.box(Finish::kTrim, {window.middle, middle_y, 0.0F}, {0.07F, kOpenHigh - kOpenLow, 0.07F});
    front.box(Finish::kTrim, {window.middle, kOpenLow + 0.03F, 0.0F}, {kOpenWide + 0.1F, 0.06F, kWall + 0.16F});
    for (const auto side : {-1.0F, 1.0F}) {
        front.box(paint, {window.middle + side * (kOpenWide / 2.0F + 0.36F), middle_y, kWall / 2.0F + 0.03F},
                  {0.66F, 1.3F, 0.06F});
    }
    front.box(Finish::kDarkWood, {window.middle, kOpenLow - 0.16F, kWall / 2.0F + 0.16F}, {kOpenWide, 0.24F, 0.3F});
    front.box(Finish::kLeaves, {window.middle, kOpenLow + 0.04F, kWall / 2.0F + 0.17F}, {kOpenWide - 0.1F, 0.2F, 0.22F});

    // The door stands open, away from the room.
    const auto hinge = door.middle + plan.door_side() * (door.half + 0.03F);
    front.box(paint, {hinge, 1.08F, -kWall / 2.0F - 0.62F}, {0.06F, 2.1F, 1.22F});
    front.box({things::Material::Wood, plan.roof}, {door.middle, kDoorHigh + 0.3F, kWall / 2.0F + 0.42F},
              {kDoorWide + 0.7F, 0.08F, 0.95F}, Carpenter::about_x(0.3F));
}

void HouseShell::build_windows(const Carpenter& here, const HousePlan& plan) {
    constexpr float kMiddle = 1.5F;
    const auto side_x = (plan.wide - kWall) / 2.0F;
    const auto back_z = (kWall - plan.deep) / 2.0F;
    for (const auto side : {-1.0F, 1.0F}) {
        add_pane(here.at({side * side_x, kMiddle, plan.deep * 0.12F}, kQuarter));
    }
    if (!plan.has_upper_floor) {
        add_pane(here.at({plan.door_x() * 0.9F, kMiddle, back_z}));
        return;
    }
    // Stairs lie along the back wall.
    const auto upper = HousePlan::kStorey + kMiddle;
    for (const auto x : {plan.door_x(), plan.window_x()}) {
        add_pane(here.at({x, upper, -back_z}));
        add_pane(here.at({x, upper, back_z}));
    }
}

void HouseShell::build_upper_floor(const Carpenter& here, const HousePlan& plan) {
    constexpr float kStairWide = 1.1F;
    constexpr float kRun = 4.2F;
    constexpr float kThick = HousePlan::kStorey - HousePlan::kRoom;
    const auto inner_x = plan.wide / 2.0F - kWall;
    const auto inner_z = plan.deep / 2.0F - kWall;
    const auto side = plan.door_side();
    const auto middle_y = HousePlan::kRoom + kThick / 2.0F;
    // They begin near the side of the window, and one arrives above the door.
    const auto foot = -side * (inner_x - 1.1F);
    const auto top = foot + side * kRun;
    const auto uphill = here.at({(foot + top) / 2.0F, HousePlan::kStorey / 2.0F, -inner_z + kStairWide / 2.0F}, side * kQuarter);
    add_stairs(uphill, kStairWide - 0.02F, kRun);
    here.box(Finish::kBoards, {0.0F, middle_y, kStairWide / 2.0F}, {2.0F * inner_x, kThick, 2.0F * inner_z - kStairWide});
    // It lies a little over the stairs, as sizes are whole millimetres and nobody may fall through a gap.
    constexpr float kOver = 0.004F;
    const auto edge = top - side * kOver;
    here.box(Finish::kBoards, {(edge + side * inner_x) / 2.0F, middle_y, -inner_z + kStairWide / 2.0F},
             {std::abs(side * inner_x - edge), kThick, kStairWide});
    here.box(Finish::kTrim, {(foot + top) / 2.0F - side * 0.2F, HousePlan::kStorey + 0.45F, -inner_z + kStairWide + 0.04F},
             {kRun - 0.4F, 0.9F, 0.06F});
}

void HouseShell::build_roof(const Carpenter& here, const HousePlan& plan) {
    constexpr float kThick = 0.14F;
    constexpr float kEaves = 0.45F;
    const auto rise = plan.roof_height();
    const auto half = plan.deep / 2.0F;
    const auto walls_end = plan.wall_height();
    const auto slope = std::atan2(rise, half);
    const Finish walls{things::Material::Stone, plan.walls};
    const Finish tiles{things::Material::Stone, plan.roof};
    // Under the tiles it is solid, and its underside is the ceiling.
    const auto beyond = kThick * std::tan(slope);
    const auto length = std::hypot(rise, half) + kEaves + beyond;
    const auto along = length / 2.0F - beyond;
    for (const auto yaw : {0.0F, 2.0F * kQuarter}) {
        const auto side = here.at({0.0F, walls_end, 0.0F}, yaw);
        side.ramp(walls, {0.0F, rise / 2.0F, -half / 2.0F}, {plan.wide, rise, half});
        side.box(tiles,
                 {0.0F, rise - std::sin(slope) * along + std::cos(slope) * kThick / 2.0F,
                  std::cos(slope) * along + std::sin(slope) * kThick / 2.0F},
                 {plan.wide + 0.7F, kThick, length}, Carpenter::about_x(slope));
    }
    here.box(Finish::kPlinth, {plan.door_side() * plan.wide * 0.3F, walls_end + (rise + 0.8F) / 2.0F, -plan.deep * 0.2F},
             {0.6F, rise + 0.8F, 0.6F});
}

}  // namespace vw::bot
