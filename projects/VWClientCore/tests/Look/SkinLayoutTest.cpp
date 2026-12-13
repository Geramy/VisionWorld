#include "../Body/PersonBytes.hpp"

#include <VWClientCore/Look/SkinLayout.hpp>

#include <gtest/gtest.h>

#include <span>

namespace vw::client {
namespace {

using Area = SkinLayout::Area;

struct Spot {
    std::uint16_t surface;
    /// In the picture of the surface.
    float u;
    float v;
    float height;
    avatar::Bone bone = avatar::Bone::Chest;
};

constexpr std::uint16_t kBody = 0;
constexpr std::uint16_t kHead = 1;
constexpr std::uint16_t kFace = 2;
constexpr std::size_t kFar = 3;

PersonFile person_with(std::span<const Spot> spots) {
    PersonBytes bytes;
    bytes.piece = 0;
    bytes.more_colors = {"a", "b", "c"};
    bytes.points.resize(spots.size());
    bytes.level.points.count = static_cast<std::uint32_t>(spots.size());
    const auto whole = [](float share) { return static_cast<std::uint16_t>(share * 65535.0F); };
    for (std::size_t i = 0; i < spots.size(); ++i) {
        auto& point = bytes.points[i];
        point.surface = spots[i].surface;
        point.uv = {whole(spots[i].u), whole(spots[i].v)};
        point.place[1] = whole(spots[i].height / bytes.size.y);
        point.bones[0] = static_cast<std::uint8_t>(spots[i].bone);
        point.weights = {255, 0, 0, 0};
    }
    return PersonFile::read(bytes.bytes()).value();
}

/// Whose body is cut from `left` to 197 and from 7 to 255, in steps of 1/256.
std::vector<Spot> standing(float left) {
    const auto u = [&](float in_skin) { return (in_skin * 256 - left) / (197 - left); };
    const auto v = [](float in_skin) { return (in_skin * 256 - 7) / 248; };
    return {{kBody, u(0.3F), v(0.0317F), 1.4F},
            {kBody, u(0.4F), v(0.5F), 0.0F},
            {kBody, u(0.57027F), v(0.3F), 1.3F, avatar::Bone::LeftHand},
            {kBody, u(0.763F), v(0.98895F), 1.3F, avatar::Bone::LeftLittleDistal},
            {kHead, 0.1F, 0.1F, 1.4F},
            {kHead, 0.9F, 0.9F, 1.8F},
            {kFace, 0.1F, 0.1F, 1.55F},
            {kFace, 0.9F, 0.9F, 1.75F}};
}

const SkinLayout::Piece* piece_of(const std::vector<SkinLayout::Piece>& pieces, std::size_t surface) {
    const auto found = std::ranges::find(pieces, surface, &SkinLayout::Piece::surface);
    return found == pieces.end() ? nullptr : &*found;
}

TEST(SkinLayoutTest, FindsHowABodyWasCutFromItsHand) {
    for (const auto left : {1.0F, 69.0F}) {
        const auto pieces = SkinLayout::of(person_with(standing(left)));
        ASSERT_EQ(pieces.size(), 5U);
        const auto* body = piece_of(pieces, kBody);
        ASSERT_NE(body, nullptr);
        EXPECT_EQ(body->in_skin, (Area{left / 256, 7.0F / 256, 197.0F / 256, 255.0F / 256}));
        EXPECT_EQ(body->in_picture, (Area{0, 0, 1, 1}));
    }
}

TEST(SkinLayoutTest, TellsTheFaceFromTheRestOfTheHead) {
    const auto pieces = SkinLayout::of(person_with(standing(1.0F)));
    ASSERT_EQ(pieces.size(), 5U);
    EXPECT_EQ(pieces[0].surface, kHead);
    EXPECT_EQ(pieces[2].surface, kFace) << "it lies on top, as it is the finest";
    EXPECT_LT(pieces[2].in_skin.right - pieces[2].in_skin.left, 0.25F);
}

TEST(SkinLayoutTest, TheSimplerLevelsHaveHeadAndBodySideBySide) {
    const auto pieces = SkinLayout::of(person_with(standing(1.0F)));
    ASSERT_EQ(pieces.size(), 5U);
    EXPECT_EQ(pieces[3].surface, kFar);
    EXPECT_EQ(pieces[4].surface, kFar);
    EXPECT_LT(pieces[3].in_picture.right, pieces[4].in_picture.left);
    EXPECT_NEAR(pieces[4].in_skin.top, 0.0317F, 0.001F);
    EXPECT_NEAR(pieces[4].in_skin.right, 0.763F, 0.001F);
}

TEST(SkinLayoutTest, KnowsWhoseSkinIsAnotherOne) {
    auto spots = standing(1.0F);
    std::erase_if(spots, [](const Spot& spot) { return spot.bone == avatar::Bone::LeftHand; });
    EXPECT_TRUE(SkinLayout::of(person_with(spots)).empty()) << "in gloves";
    EXPECT_TRUE(SkinLayout::of(PersonFile::read(PersonBytes{}.bytes()).value()).empty());
}

}  // namespace
}  // namespace vw::client
