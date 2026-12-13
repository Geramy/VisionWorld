#include <VWClientCore/World/OwnMovement.hpp>

#include "Cities.hpp"

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

const wire::WorldPosition kStart = kCities.place(0, 0, {512, 0, 512});

wire::AvatarState server_says(std::uint32_t sequence) {
    return {1, sequence, kStart, {}, 0, 1};
}

TEST(OwnMovementTest, MovesAtOnceAndFacesTheWayItGoes) {
    OwnMovement own{kStart};
    const auto move = own.move_by({-2, 0, 0}, 0.5F, 10);
    EXPECT_EQ(move.sequence(), 1U);
    EXPECT_FLOAT_EQ(move.velocity().x(), -4.0F);
    EXPECT_FLOAT_EQ(move.yaw(), std::numbers::pi_v<float> / 2);
    EXPECT_FLOAT_EQ(offset_between(kStart, own.position()).x(), -2.0F);

    const auto still = own.move_by({}, 0.5F, 20);
    EXPECT_FLOAT_EQ(still.yaw(), move.yaw());

    const auto looking_aside = own.move_by({-2, 0, 0}, 0.5F, 30, 1.0F);
    EXPECT_FLOAT_EQ(looking_aside.yaw(), 1.0F);
}

void walk(OwnMovement& own, std::uint32_t moves) {
    for (std::uint32_t i = 0; i < moves; ++i) {
        static_cast<void>(own.move_by({1, 0, 0}, 1, 0));
    }
}

TEST(OwnMovementTest, GoesBackOnlyWhenTheServerKeepsDisagreeing) {
    OwnMovement own{kStart};
    // The same patience again after the first time.
    for (int i = 0; i < 2; ++i) {
        walk(own, OwnMovement::kMaxUnconfirmedMoves);
        for (std::uint32_t picture = 0; picture < 2 * OwnMovement::kMaxPicturesWithoutNews; ++picture) {
            EXPECT_FALSE(own.reconcile(server_says(0)));
        }
        walk(own, 1);
        EXPECT_TRUE(own.reconcile(server_says(0)));
        EXPECT_FLOAT_EQ(length(offset_between(kStart, own.position())), 0.0F);
    }
}

TEST(OwnMovementTest, ABreakOfTheConnectionIsNoDisagreement) {
    OwnMovement own{kStart};
    walk(own, 10);
    EXPECT_FALSE(own.reconcile(server_says(9)));
    walk(own, 300);
    for (std::uint32_t picture = 1; picture < OwnMovement::kMaxPicturesWithoutNews; ++picture) {
        EXPECT_FALSE(own.reconcile(server_says(9)));
    }
    EXPECT_FALSE(own.reconcile(server_says(305)));
    EXPECT_FLOAT_EQ(length(offset_between(kStart, own.position())), 310.0F);
}

}  // namespace
}  // namespace vw::client
