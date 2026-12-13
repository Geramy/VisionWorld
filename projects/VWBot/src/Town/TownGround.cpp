#include <VWBot/Town/Carpenter.hpp>
#include <VWBot/Town/TownGround.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace vw::bot {
namespace {

/// The land has a height for each metre.
constexpr float kStepMetres = 1.0F;
/// So much of the paving is to be seen above the land at least.
constexpr float kAboveMetres = 0.04F;

}  // namespace

template <typename Visit>
void TownGround::visit(const Field& field, const Visit& visit) const {
    const auto steps_x = std::max(1, static_cast<int>(std::ceil((field.high_x - field.low_x) / kStepMetres)));
    const auto steps_z = std::max(1, static_cast<int>(std::ceil((field.high_z - field.low_z) / kStepMetres)));
    for (int j = 0; j <= steps_z; ++j) {
        for (int i = 0; i <= steps_x; ++i) {
            const auto x = std::lerp(field.low_x, field.high_x, static_cast<float>(i) / static_cast<float>(steps_x));
            const auto z = std::lerp(field.low_z, field.high_z, static_cast<float>(j) / static_cast<float>(steps_z));
            visit(x, z, land_(x, z));
        }
    }
}

TownGround::Slab TownGround::fitted(const Field& field) const {
    // The plane with the least squares. Points lie evenly, so both slopes stand for themselves.
    const auto middle_x = (field.low_x + field.high_x) / 2.0F;
    const auto middle_z = (field.low_z + field.high_z) / 2.0F;
    float count = 0.0F;
    float sum = 0.0F;
    float with_x = 0.0F;
    float with_z = 0.0F;
    float squares_x = 0.0F;
    float squares_z = 0.0F;
    visit(field, [&](float x, float z, float height) {
        const auto dx = x - middle_x;
        const auto dz = z - middle_z;
        count += 1.0F;
        sum += height;
        with_x += dx * height;
        with_z += dz * height;
        squares_x += dx * dx;
        squares_z += dz * dz;
    });
    Slab slab{.field = field, .height = sum / count, .along_x = with_x / squares_x, .along_z = with_z / squares_z};
    auto below = -std::numeric_limits<float>::infinity();
    visit(field, [&](float x, float z, float height) { below = std::max(below, height - slab.at(x, z)); });
    slab.height += below + kAboveMetres;
    return slab;
}

void TownGround::pave(TownPieces& pieces, const Field& field, const Finish& finish) {
    pave(pieces, field, 1, 1, finish);
}

void TownGround::pave(TownPieces& pieces, const Field& field, int across, int down, const Finish& finish) {
    const auto slab = fitted(field);
    const auto turn = Carpenter::about_z(std::atan(slab.along_x)) * Carpenter::about_x(-std::atan(slab.along_z));
    const auto deepest = slab.height - lowest(field) +
                         std::abs(slab.along_x) * (field.high_x - field.low_x) / 2.0F +
                         std::abs(slab.along_z) * (field.high_z - field.low_z) / 2.0F;
    const auto thick = deepest + 0.15F;
    const auto wide = (field.high_x - field.low_x) / static_cast<float>(across);
    const auto deep = (field.high_z - field.low_z) / static_cast<float>(down);
    for (int j = 0; j < down; ++j) {
        for (int i = 0; i < across; ++i) {
            const auto x = field.low_x + (static_cast<float>(i) + 0.5F) * wide;
            const auto z = field.low_z + (static_cast<float>(j) + 0.5F) * deep;
            const Carpenter here{pieces, {x, slab.at(x, z), z}};
            here.box(finish, turn.turn({0.0F, -thick / 2.0F, 0.0F}),
                     {wide * std::hypot(1.0F, slab.along_x), thick, deep * std::hypot(1.0F, slab.along_z)}, turn);
        }
    }
    slabs_.push_back(slab);
}

float TownGround::at(float x, float z) const {
    auto height = land_(x, z);
    for (const auto& slab : slabs_) {
        if (slab.field.holds(x, z)) {
            height = std::max(height, slab.at(x, z));
        }
    }
    return height;
}

float TownGround::lowest(const Field& field) const {
    auto found = std::numeric_limits<float>::infinity();
    visit(field, [&](float, float, float height) { found = std::min(found, height); });
    return found;
}

float TownGround::highest(const Field& field) const {
    auto found = -std::numeric_limits<float>::infinity();
    visit(field, [&](float, float, float height) { found = std::max(found, height); });
    return found;
}

}  // namespace vw::bot
