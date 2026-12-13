#include <VWShared/Globe/PieceId.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <bit>
#include <set>
#include <vector>

namespace vw::globe {
namespace {

constexpr auto kLast = PieceId::kCells;

std::vector<PieceId> all_pieces(std::uint8_t level) {
    std::vector<PieceId> all;
    for (std::uint8_t patch = 0; patch < PatchNet::kPatches; ++patch) {
        for (std::uint32_t row = 0; row < 1U << level; ++row) {
            for (std::uint32_t column = 0; column < 1U << level; ++column) {
                all.push_back({patch, level, column, row});
            }
        }
    }
    return all;
}

/// The finest pieces along all sides of all patches, and some from their middles.
std::vector<PieceId> pieces_at_sides() {
    constexpr auto kEnd = (1U << PieceId::kFinest) - 1;
    std::vector<PieceId> all;
    for (std::uint8_t patch = 0; patch < PatchNet::kPatches; ++patch) {
        for (const auto along : {0U, 1U, 5'000U, kEnd / 2, kEnd / 2 + 1, kEnd - 1, kEnd}) {
            for (const auto across : {0U, 1U, 9'000U, kEnd}) {
                all.push_back({patch, PieceId::kFinest, along, across});
                all.push_back({patch, PieceId::kFinest, across, along});
            }
        }
    }
    return all;
}

/// The bits of all points of a side. Two pieces that share it count them in their own way.
using Bits = std::array<std::uint64_t, 3>;
std::set<Bits> side_of(const PieceId& piece, PatchNet::Side side) {
    std::set<Bits> bits;
    for (std::uint32_t i = 0; i <= kLast; ++i) {
        const auto point = side == PatchNet::Side::FirstRow     ? piece.direction_at(i, 0)
                           : side == PatchNet::Side::LastRow     ? piece.direction_at(i, kLast)
                           : side == PatchNet::Side::FirstColumn ? piece.direction_at(0, i)
                                                                 : piece.direction_at(kLast, i);
        bits.insert({std::bit_cast<std::uint64_t>(point.x), std::bit_cast<std::uint64_t>(point.y),
                     std::bit_cast<std::uint64_t>(point.z)});
    }
    return bits;
}

/// Each neighbour leads back over one of its sides, and has the same points there, bit by bit.
void expect_to_fit(const PieceId& piece) {
    for (const auto side : PatchNet::kSides) {
        const auto next = piece.beyond(side);
        ASSERT_TRUE(next.is_valid());
        ASSERT_NE(next, piece);
        const auto back = std::ranges::find_if(PatchNet::kSides, [&](auto other) {
            return next.beyond(other) == piece && side_of(next, other) == side_of(piece, side);
        });
        EXPECT_NE(back, PatchNet::kSides.end())
            << int{piece.patch} << " " << piece.column << " " << piece.row << " side " << static_cast<int>(side);
    }
}

TEST(PieceIdTest, NeighboursShareTheirSides) {
    for (const auto& piece : all_pieces(2)) {
        expect_to_fit(piece);
    }
    for (const auto& piece : pieces_at_sides()) {
        expect_to_fit(piece);
    }
}

TEST(PieceIdTest, FindsThePieceUnderAPlace) {
    for (const auto& piece : pieces_at_sides()) {
        for (const auto& spot : {PieceId::Spot{0.01, 0.01}, {64.0, 64.0}, {127.99, 0.5}, {3.25, 127.5}}) {
            const auto direction = piece.direction_at(spot);
            ASSERT_EQ(PieceId::containing(direction, piece.level), piece);
            const auto found = piece.spot_of(direction * 1'441'000.0);
            EXPECT_NEAR(found.column, spot.column, 1.0e-6);
            EXPECT_NEAR(found.row, spot.row, 1.0e-6);
            EXPECT_EQ(PieceId::containing(direction, 3), piece.within(3));
        }
    }
}

TEST(PieceIdTest, CoarsePiecesUseThePointsOfFineOnes) {
    const PieceId fine{2, 9, 77, 140};
    const auto coarse = fine.within(6);
    EXPECT_EQ(coarse, (PieceId{2, 6, 9, 17}));
    // 8 cells are one, and this piece is the sixth of eight in both ways.
    EXPECT_EQ(fine.direction_at(16, 8), coarse.direction_at(5 * 16 + 2, 4 * 16 + 1));
}

/// The numbers that were told to people, in metres and for the finest cells.
TEST(PieceIdTest, CellsDifferLittle) {
    auto shortest = 10.0;
    auto longest = 0.0;
    for (const auto& piece : pieces_at_sides()) {
        const auto corner = piece.direction_at(64, 64);
        for (const auto& next : {piece.direction_at(65, 64), piece.direction_at(64, 65)}) {
            const auto metres = (next - corner).length() * Ball::kRadiusMetres;
            shortest = std::min(shortest, metres);
            longest = std::max(longest, metres);
        }
    }
    EXPECT_GT(shortest, 0.76);
    EXPECT_LT(longest, 1.09);
    EXPECT_NEAR((PieceId{0, PieceId::kFinest, 0, 0}.cell_metres()), 0.99, 0.01);
}

/// Every processor has to come to the same bytes. The numbers are from arm64.
TEST(PieceIdTest, IsTheSameOnEveryProcessor) {
    std::uint64_t digest = 14'695'981'039'346'656'037U;
    const auto add = [&digest](double part) {
        digest = (digest ^ std::bit_cast<std::uint64_t>(part)) * 1'099'511'628'211U;
    };
    for (const auto& piece : pieces_at_sides()) {
        for (std::uint32_t i = 0; i <= kLast; i += 7) {
            const auto point = piece.direction_at(i, 3 * i % kLast);
            const auto spot = piece.spot_of(point * 1'440'017.3);
            for (const auto part : {point.x, point.y, point.z, spot.column, spot.row}) {
                add(part);
            }
        }
    }
    EXPECT_EQ(digest, 7'748'686'374'927'563'905U);
}

}  // namespace
}  // namespace vw::globe
