#include "Ground.hpp"

#include <VWShared/Globe/PieceId.hpp>

#include <set>

namespace vw::bench {
namespace {

constexpr std::uint32_t kCells = 32;

[[nodiscard]] Ground square_of(const globe::PieceId& piece, std::uint32_t column,
                               std::uint32_t row, bool is_level) {
    const auto place = [&](std::uint32_t c, std::uint32_t r) {
        const auto direction = piece.direction_at(column + c, row + r);
        return globe::Place::above(direction, Scene::height(direction, is_level));
    };
    Ground ground;
    ground.origin = place(kCells / 2, kCells / 2);
    for (std::uint32_t r = 0; r <= kCells; ++r) {
        for (std::uint32_t c = 0; c <= kCells; ++c) {
            const auto way = place(c, r) - ground.origin;
            ground.corners.push_back({static_cast<float>(way.x), static_cast<float>(way.y),
                                      static_cast<float>(way.z)});
        }
    }
    const auto across = place(1, 0) - place(0, 0);
    const auto along = place(0, 1) - place(0, 0);
    const bool turns_left = across.cross(along).dot(ground.origin.up()) > 0.0;
    const auto add = [&](std::uint32_t a, std::uint32_t b, std::uint32_t c) {
        ground.triangles.insert(ground.triangles.end(),
                                {a, turns_left ? b : c, turns_left ? c : b});
    };
    for (std::uint32_t r = 0; r < kCells; ++r) {
        for (std::uint32_t c = 0; c < kCells; ++c) {
            const auto near_left = r * (kCells + 1) + c;
            const auto far_left = near_left + kCells + 1;
            add(near_left, near_left + 1, far_left);
            add(far_left + 1, far_left, near_left + 1);
        }
    }
    return ground;
}

}  // namespace

std::vector<Ground> Ground::pieces_around(const Scene& scene) {
    // What was thrown far lands nowhere, so the land around the first place is enough.
    constexpr int kAround = 2;
    const auto middle = scene.bodies[scene.bodies.size() / 2].place;
    std::set<globe::PieceId> pieces{
        globe::PieceId::containing(middle.from_centre(), globe::PieceId::kFinest)};
    for (int i = 0; i < kAround; ++i) {
        for (const auto& piece : std::set{pieces}) {
            for (const auto& next : piece.neighbours()) {
                pieces.insert(next);
            }
        }
    }
    std::vector<Ground> squares;
    for (const auto& piece : pieces) {
        for (std::uint32_t row = 0; row < globe::PieceId::kCells; row += kCells) {
            for (std::uint32_t column = 0; column < globe::PieceId::kCells; column += kCells) {
                squares.push_back(square_of(piece, column, row, scene.is_level));
            }
        }
    }
    return squares;
}

}  // namespace vw::bench
