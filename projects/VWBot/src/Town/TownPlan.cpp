#include <VWBot/Town/HouseRooms.hpp>
#include <VWBot/Town/HouseShell.hpp>
#include <VWBot/Town/StreetThings.hpp>
#include <VWBot/Town/TownPlan.hpp>

#include <VWShared/Things/ThingPlace.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <utility>

namespace vw::bot {
namespace {

using Field = TownGround::Field;

constexpr float kMain = TownPlan::kMainStreetZ;
constexpr float kMainHalf = 3.0F;
constexpr float kLaneHalf = 2.0F;
constexpr float kNorthLane = 448.0F;
constexpr float kSouthLane = 576.0F;
constexpr float kMiddleX = 128.0F;
/// The streets that join the lanes with the main street.
constexpr std::array kCrossings{64.0F, kMiddleX, 192.0F};
constexpr Field kSquare{112.0F, 496.0F, 144.0F, 528.0F};
constexpr Field kLookout{240.0F, 504.0F, 252.0F, 520.0F};
constexpr float kSlab = 16.0F;

Field grown(const Field& field, float by) {
    return {field.low_x - by, field.low_z - by, field.high_x + by, field.high_z + by};
}

/// The same for the same place, between 0 and 1.
float chance(int x, int z, std::uint32_t kind) {
    auto mixed = static_cast<std::uint32_t>(x) * 73'856'093U ^ static_cast<std::uint32_t>(z) * 19'349'663U ^ kind * 83'492'791U;
    mixed = (mixed ^ mixed >> 13U) * 1'274'126'177U;
    return static_cast<float>((mixed ^ mixed >> 16U) & 0xFFFFU) / 65'535.0F;
}

}  // namespace

TownPieces TownPlan::make(const TownGround::Land& land) {
    TownPlan plan{land};
    plan.add_streets();
    plan.add_square();
    for (std::size_t i = 0; i < TownHouses::kAll.size(); ++i) {
        auto house = TownHouses::kAll[i];
        house.plan.walls = TownHouses::kWalls[i * 3 % TownHouses::kWalls.size()];
        house.plan.roof = TownHouses::kRoofs[i * 5 / 2 % TownHouses::kRoofs.size()];
        house.plan.paint = TownHouses::kPaints[i * 2 % TownHouses::kPaints.size()];
        plan.add_house(house);
    }
    plan.add_lookout();
    plan.add_lanterns();
    plan.add_shelves();
    plan.add_trees();
    return std::move(plan.pieces_);
}

Carpenter TownPlan::on_ground(float x, float z, float yaw) {
    return {pieces_, {x, ground_.at(x, z), z}, yaw};
}

void TownPlan::add_streets() {
    const auto pave = [&](const Field& field) {
        ground_.pave(pieces_, field);
        taken_.push_back(grown(field, 0.9F));
    };
    for (auto x = 2.0F; x < kLookout.low_x;) {
        const auto end = std::floor(x / kSlab + 1.0F) * kSlab;
        if (x < kSquare.low_x || x >= kSquare.high_x) {
            pave({x, kMain - kMainHalf, end, kMain + kMainHalf});
        }
        x = end;
    }
    for (const auto lane : {kNorthLane, kSouthLane}) {
        for (auto x = kCrossings.front(); x < kCrossings.back(); x += kSlab) {
            pave({x, lane - kLaneHalf, x + kSlab, lane + kLaneHalf});
        }
    }
    for (const auto x : kCrossings) {
        const auto middle = x == kMiddleX ? (kSquare.high_z - kSquare.low_z) / 2.0F : kMainHalf;
        const std::array<std::pair<float, float>, 2> ways{{{kNorthLane + kLaneHalf, kMain - middle}, {kMain + middle, kSouthLane - kLaneHalf}}};
        for (const auto& [from, to] : ways) {
            const auto slabs = std::ceil((to - from) / kSlab);
            for (auto i = 0.0F; i < slabs; i += 1.0F) {
                pave({x - kLaneHalf, std::lerp(from, to, i / slabs), x + kLaneHalf, std::lerp(from, to, (i + 1.0F) / slabs)});
            }
        }
    }
}

void TownPlan::add_square() {
    ground_.pave(pieces_, kSquare, Finish{things::Material::Stone, 0xC8'BC'A6});
    taken_.push_back(grown(kSquare, 1.0F));
    StreetThings::fountain(on_ground(kMiddleX, kMain));
    StreetThings::clock_tower(on_ground(kMiddleX, 491.0F));
    constexpr auto kQuarter = std::numbers::pi_v<float> / 2.0F;
    for (int side = 0; side < 4; ++side) {
        const auto yaw = static_cast<float>(side) * kQuarter;
        const auto corner = yaw + kQuarter / 2.0F;
        StreetThings::bench(on_ground(kMiddleX - std::sin(corner) * 6.5F, kMain - std::cos(corner) * 6.5F, corner));
        StreetThings::leafy_tree(on_ground(kMiddleX + std::sin(corner) * 17.5F, kMain + std::cos(corner) * 17.5F), 1.25F,
                                 static_cast<std::uint32_t>(side));
    }
    constexpr std::array<std::array<std::uint32_t, 2>, 4> kColors{{{0xC8'4B'31, 0xE0'A9'3B}, {0xE8'E0'D0, 0x7B'A0'3C}, {0x3F'6E'7A, 0xD8'5A'3A}, {0xD9'A4'41, 0x8E'4A'7B}}};
    for (std::size_t i = 0; i < kColors.size(); ++i) {
        constexpr std::array kStalls{116.5F, 121.5F, 134.5F, 139.5F};
        StreetThings::stall(on_ground(kStalls[i], 523.5F, TownHouses::kNorth), kColors[i][0], kColors[i][1]);
    }
    for (const auto z : {499.5F, 503.5F, 507.0F}) {
        StreetThings::parasol_table(on_ground(114.5F, z), z == 503.5F ? 0xF0'EA'DCU : 0xC8'4B'31U);
    }
}

Carpenter TownPlan::on_floor(const TownHouses::House& house) {
    return {pieces_, {house.x, floor_of(house), house.z}, house.yaw};
}

float TownPlan::floor_of(const TownHouses::House& house) const {
    return ground_.highest(house.field()) + 0.12F;
}

void TownPlan::add_house(const TownHouses::House& house) {
    const auto& plan = house.plan;
    const bool is_sideways = house.looks_sideways();
    const auto field = house.field();
    const auto floor = floor_of(house);
    const auto here = on_floor(house);
    HouseShell::build(here, plan, floor - ground_.lowest(field) + 0.4F);
    HouseRooms::furnish(here, plan);
    taken_.push_back(grown(field, 1.0F));

    // Where one comes out of the door, in the city.
    const auto out = [&](float ahead) {
        const auto turned = Carpenter::about_y(house.yaw).turn({plan.door_x(), 0.0F, plan.deep / 2.0F + 0.15F + ahead});
        return avatar::Vector3{house.x + turned.x, 0.0F, house.z + turned.z};
    };
    const auto first = out(0.0F);
    const auto last = out(2.4F);
    constexpr float kHalf = 0.75F;
    const Field path{std::min(first.x, last.x) - (is_sideways ? 0.0F : kHalf), std::min(first.z, last.z) - (is_sideways ? kHalf : 0.0F),
                     std::max(first.x, last.x) + (is_sideways ? 0.0F : kHalf), std::max(first.z, last.z) + (is_sideways ? kHalf : 0.0F)};
    ground_.pave(pieces_, path, Finish::kPaving);
    taken_.push_back(grown(path, 0.5F));
    const auto at_door = out(0.7F);
    const auto rise = floor - ground_.at(at_door.x, at_door.z);
    constexpr float kStep = 0.28F;
    constexpr float kTread = 0.4F;
    const auto steps = std::ceil(rise / kStep) - 1.0F;
    for (auto i = 1.0F; i <= steps; i += 1.0F) {
        const auto top = -rise * i / (steps + 1.0F);
        const auto bottom = -rise - 0.3F;
        here.box(Finish::kPlinth, {plan.door_x(), (top + bottom) / 2.0F, plan.deep / 2.0F + 0.15F + (i - 0.5F) * kTread},
                 {1.7F, top - bottom, kTread});
    }
}

void TownPlan::add_lookout() {
    StreetThings::gate(on_ground(7.0F, kMain, TownHouses::kEast));
    ground_.pave(pieces_, kLookout, Finish::kBoards);
    taken_.push_back(grown(kLookout, 1.0F));
    for (const auto z : {507.0F, 512.0F, 517.0F}) {
        StreetThings::bench(on_ground(248.0F, z, TownHouses::kEast));
    }
    const auto rail = on_ground(251.6F, kMain, TownHouses::kEast);
    rail.box(Finish::kTrim, {0.0F, 0.95F, 0.0F}, {15.6F, 0.08F, 0.12F});
    for (const auto x : {-7.6F, -3.8F, 0.0F, 3.8F, 7.6F}) {
        rail.box(Finish::kTrim, {x, 0.4F, 0.0F}, {0.12F, 1.1F, 0.12F});
    }
    const auto mast = on_ground(250.5F, 504.8F);
    mast.box(Finish::kTrim, {0.0F, 4.2F, 0.0F}, {0.12F, 8.6F, 0.12F});
    mast.box({things::Material::Cloth, 0x3F'6E'7A}, {-0.9F, 7.8F, 0.0F}, {1.7F, 1.0F, 0.04F}, Carpenter::about_y(0.25F));
}

void TownPlan::add_lanterns() {
    const auto add = [&](float x, float z) {
        if (has_room(x, z, 4)) {
            StreetThings::lantern(on_ground(x, z));
        }
    };
    bool is_north = true;
    for (const auto x : {10.5F, 33.0F, 60.0F, 68.5F, 95.0F, 160.5F, 188.0F, 196.5F, 223.0F, 238.5F}) {
        add(x, kMain + (is_north ? -1.0F : 1.0F) * (kMainHalf + 0.5F));
        is_north = !is_north;
    }
    for (const auto x : {kSquare.low_x + 1.0F, kSquare.high_x - 1.0F}) {
        add(x, kSquare.low_z + 1.0F);
        add(x, kSquare.high_z - 1.0F);
    }
    for (const auto x : kCrossings) {
        add(x + 2.5F, kNorthLane + 2.5F);
        add(x - 2.5F, 480.5F);
        add(x + 2.5F, 545.0F);
        add(x - 2.5F, kSouthLane - 2.5F);
    }
}

void TownPlan::add_shelves() {
    for (const auto& house : TownHouses::kAll) {
        const auto back = Carpenter::about_y(house.yaw).turn({0.0F, 0.0F, -house.plan.deep / 2.0F});
        if (!house.plan.has_upper_floor && has_room(house.x + back.x, house.z + back.z, HouseRooms::kShelfThings)) {
            HouseRooms::add_shelf(on_floor(house), house.plan);
        }
    }
}

void TownPlan::add_trees() {
    constexpr int kApart = 7;
    for (int row = 0; row * kApart < static_cast<int>(kGround.high_z - kGround.low_z); ++row) {
        for (int column = 0; column * kApart < static_cast<int>(kGround.high_x - kGround.low_x); ++column) {
            const auto x = kGround.low_x + (static_cast<float>(column) + 0.15F + 0.7F * chance(column, row, 1)) * kApart;
            const auto z = kGround.low_z + (static_cast<float>(row) + 0.15F + 0.7F * chance(column, row, 2)) * kApart;
            // Fewer towards the edges, where the town ends.
            const auto outside = std::max(std::abs(x - kMiddleX) / 128.0F, std::abs(z - kMain) / 112.0F);
            const auto kind = chance(column, row, 3);
            if (outside > 0.96F || chance(column, row, 4) < 0.25F + 0.6F * outside || !has_room(x, z, 5) || x > 226.0F) {
                continue;
            }
            const auto size = 0.8F + 0.5F * chance(column, row, 5);
            if (kind < 0.62F && is_free(x, z, 1.4F * size)) {
                StreetThings::leafy_tree(on_ground(x, z), size, static_cast<std::uint32_t>(kind * 16.0F));
            } else if (kind < 0.85F && is_free(x, z, 1.5F * size)) {
                StreetThings::fir(on_ground(x, z), size);
            } else if (is_free(x, z, 1.0F)) {
                constexpr std::array<std::uint32_t, 4> kFlowers{0xD8'5A'6A, 0xE8'C2'4A, 0xA0'6C'C8, 0xF0'F0'F0};
                StreetThings::flower_bed(on_ground(x, z), kFlowers[static_cast<std::size_t>(column + row) % kFlowers.size()]);
            }
        }
    }
}

bool TownPlan::is_free(float x, float z, float around) const {
    return std::ranges::none_of(taken_, [&](const Field& field) { return grown(field, around).holds(x, z); });
}

bool TownPlan::has_room(float x, float z, std::size_t things) const {
    constexpr std::size_t kMost = 100;
    constexpr float kCell = 32.0F;
    const auto cell = [](float metres) { return static_cast<int>(metres / kCell); };
    const auto there = std::ranges::count_if(pieces_, [&](const TownPiece& piece) {
        const auto place = piece.pose.place.metres();
        return cell(place.x) == cell(x) && cell(place.z) == cell(z);
    });
    return static_cast<std::size_t>(there) + things <= kMost;
}

}  // namespace vw::bot
