#include "GlbPlace.hpp"

#include "GlbData.hpp"

#include <VWShared/Avatar/Rotation.hpp>

#include <cmath>

namespace vw::scan {
namespace {

template <std::size_t Count>
std::array<float, Count> numbers(flexbuffers::Reference list, std::array<float, Count> otherwise) {
    if (list.IsNull()) {
        return otherwise;
    }
    if (!list.IsUntypedVector() || list.AsVector().size() != Count) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    std::array<float, Count> all{};
    for (std::size_t i = 0; i < Count; ++i) {
        const flexbuffers::Reference value = list.AsVector()[i];
        // Larger numbers do not fit into a float, and no thing needs them.
        if (!value.IsNumeric() || !(std::abs(value.AsDouble()) < 1e9)) {
            throw GlbStop{GlbTrouble::kDamaged};
        }
        all[i] = static_cast<float>(value.AsDouble());
    }
    return all;
}

}  // namespace

GlbPlace::GlbPlace(const flexbuffers::Map& node) {
    if (!node["matrix"].IsNull()) {
        const auto m = numbers<16>(node["matrix"], {});
        for (std::size_t column = 0; column < 4; ++column) {
            columns_[column] = {m[column * 4], m[column * 4 + 1], m[column * 4 + 2]};
        }
        return;
    }
    const auto turn = numbers<4>(node["rotation"], {0, 0, 0, 1});
    const float length = std::hypot(std::hypot(turn[0], turn[1]), std::hypot(turn[2], turn[3]));
    if (!(length > 1e-6F)) {
        throw GlbStop{GlbTrouble::kDamaged};
    }
    const avatar::Rotation rotation{turn[0] / length, turn[1] / length, turn[2] / length, turn[3] / length};
    const auto size = numbers<3>(node["scale"], {1, 1, 1});
    for (std::size_t column = 0; column < 3; ++column) {
        const avatar::Vector3 axis{columns_[column][0], columns_[column][1], columns_[column][2]};
        const avatar::Vector3 turned = rotation.turn(axis) * size[column];
        columns_[column] = {turned.x, turned.y, turned.z};
    }
    columns_[3] = numbers<3>(node["translation"], {0, 0, 0});
}

GlbPlace GlbPlace::operator*(const GlbPlace& inner) const {
    GlbPlace both;
    for (std::size_t column = 0; column < 4; ++column) {
        for (std::size_t row = 0; row < 3; ++row) {
            both.columns_[column][row] = columns_[0][row] * inner.columns_[column][0] +
                                         columns_[1][row] * inner.columns_[column][1] +
                                         columns_[2][row] * inner.columns_[column][2] +
                                         (column == 3 ? columns_[3][row] : 0.0F);
        }
    }
    return both;
}

avatar::Vector3 GlbPlace::point(const std::array<float, 3>& from) const {
    const auto row = [&](std::size_t r) {
        return columns_[0][r] * from[0] + columns_[1][r] * from[1] + columns_[2][r] * from[2] +
               columns_[3][r];
    };
    return {row(0), row(1), row(2)};
}

GlbPlace::Column GlbPlace::across(int first, int second) const {
    const Column& a = columns_[static_cast<std::size_t>(first)];
    const Column& b = columns_[static_cast<std::size_t>(second)];
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

bool GlbPlace::is_mirror() const {
    const Column side = across(1, 2);
    return columns_[0][0] * side[0] + columns_[0][1] * side[1] + columns_[0][2] * side[2] < 0.0F;
}

avatar::Vector3 GlbPlace::direction(const std::array<float, 3>& from) const {
    // Directions of a surface stay upright on it only with the cross products of the columns.
    const std::array sides{across(1, 2), across(2, 0), across(0, 1)};
    const float sign = is_mirror() ? -1.0F : 1.0F;
    const auto row = [&](std::size_t r) {
        return sign * (sides[0][r] * from[0] + sides[1][r] * from[1] + sides[2][r] * from[2]);
    };
    const avatar::Vector3 turned{row(0), row(1), row(2)};
    const float length = std::hypot(turned.x, turned.y, turned.z);
    if (!(length > 0.0F) || !std::isfinite(length)) {
        return {0.0F, 1.0F, 0.0F};
    }
    return turned * (1.0F / length);
}

}  // namespace vw::scan
