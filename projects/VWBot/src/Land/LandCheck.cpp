#include <VWBot/Land/LandCheck.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Globe/PiecesAround.hpp>

#include <algorithm>
#include <cmath>

namespace vw::bot {
namespace {

using globe::PieceId;
using Side = globe::PatchNet::Side;

constexpr auto kLast = PieceId::kCells;

/// The sample `along` one side of a piece.
PieceId::Spot on_side(Side side, std::uint32_t along) {
    switch (side) {
        case Side::FirstRow:
            return {static_cast<double>(along), 0.0};
        case Side::LastColumn:
            return {kLast, static_cast<double>(along)};
        case Side::LastRow:
            return {static_cast<double>(along), kLast};
        case Side::FirstColumn:
            return {0.0, static_cast<double>(along)};
    }
    return {};
}

float sample_at(const TerrainChunk& chunk, const PieceId::Spot& spot) {
    return chunk.sample(static_cast<std::size_t>(std::lround(spot.column)),
                        static_cast<std::size_t>(std::lround(spot.row)));
}

/// Rows and columns of the other may run another way, so the places themselves are compared.
bool meet(const TerrainChunk& chunk, const TerrainChunk& other, Side side) {
    for (std::uint32_t along = 0; along <= kLast; ++along) {
        const auto spot = on_side(side, along);
        const auto there = other.id().spot_of(chunk.id().direction_at(spot));
        if (sample_at(chunk, spot) != sample_at(other, there)) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::size_t LandCheck::count_gaps(const TerrainMap& land) {
    std::size_t gaps = 0;
    for (const auto& [id, chunk] : land) {
        for (const auto side : globe::PatchNet::kSides) {
            const auto beside = id.beyond(side);
            const auto other = id < beside ? land.find(beside) : nullptr;
            gaps += other && !meet(*chunk, *other, side) ? 1 : 0;
        }
    }
    return gaps;
}

std::size_t LandCheck::count_differences(const TerrainMap& a, const TerrainMap& b) {
    return static_cast<std::size_t>(std::ranges::count_if(a, [&](const auto& entry) {
        const auto& [id, chunk] = entry;
        const auto other = b.find(id);
        return other && other->version() == chunk->version() &&
               !std::ranges::equal(other->heights(), chunk->heights());
    }));
}

bool LandCheck::surrounds(const TerrainMap& land, const wire::WorldPosition& position) {
    const auto around = globe::PiecesAround::within(kNearMetres, place_of(position), PieceId::kFinest);
    return std::ranges::all_of(around, [&](const auto& near) { return land.find(near.piece) != nullptr; });
}

}  // namespace vw::bot
