#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWScanCore/Pack/PackMaker.hpp>

#include "TestPack.hpp"

#include <gtest/gtest.h>

#include <random>

namespace vw::scan {
namespace {

/// Two squares, the first one with a picture that repeats and the second with holes.
ByteBuffer two_squares() {
    auto model = squares(2, 0.5F);
    for (std::size_t i = 0; i < 4; ++i) {
        model.levels[0].picture_places[i][0] *= 4.0F;
    }
    model.levels[0].colors.assign(8, {1.0F, 0.0F, 0.0F});
    auto pictures = plain(2, 64);
    pictures[1].points[70][3] = 0;
    model.materials[1].is_see_through = true;
    const auto pack = PackMaker::make(model, pictures);
    std::vector<Sha256::Digest> names(pack.pages.size());
    for (std::size_t i = 0; i < names.size(); ++i) {
        names[i].fill(static_cast<std::uint8_t>(i + 1));
    }
    return ModelFile::write(model, pack, names);
}

TEST(ModelFileTest, GivesBackWhatWasWritten) {
    const auto file = ModelFile::read(two_squares());
    ASSERT_TRUE(file);
    const auto& table = file->table();
    ASSERT_EQ(table.levels()->size(), 1U);
    const auto& level = *table.levels()->Get(0);
    EXPECT_EQ(level.points()->size(), 8U);
    EXPECT_EQ(level.corners()->size(), 12U);
    EXPECT_NEAR(level.triangle_area(), 0.125F, 1e-6F);
    ASSERT_EQ(level.groups()->size(), 2U);
    EXPECT_EQ(level.groups()->Get(0)->solidity(), 0);
    EXPECT_EQ(level.groups()->Get(1)->solidity(), 1);
    const auto& repeating = *table.materials()->Get(0);
    EXPECT_EQ((*repeating.picture_size())[0], 4.0F);
    EXPECT_EQ(repeating.color().width(), 65535);
    const auto& last = *level.points()->Get(6);
    EXPECT_EQ((*last.place())[0], 65535);
    EXPECT_EQ((*last.place())[2], 65535);
    EXPECT_EQ((*last.normal())[0], 0);
    EXPECT_EQ(last.dye(), 0xFF0000FFU);
    EXPECT_EQ(table.pages()->Get(1)->side(), 128);
    EXPECT_EQ((*table.pages()->Get(1)->name())[5], 2);
}

TEST(ModelFileTest, KeepsToTheLimits) {
    const auto file = two_squares();
    EXPECT_TRUE(ModelFile::read(file, {.triangles = 4, .levels = 1, .pages = 2, .materials = 2}));
    EXPECT_FALSE(ModelFile::read(file, {.triangles = 3}));
    EXPECT_FALSE(ModelFile::read(file, {.pages = 1}));
    EXPECT_FALSE(ModelFile::read(file, {.materials = 1}));
    EXPECT_FALSE(ModelFile::read(file, {.longest_side_metres = 0.4F}));
    EXPECT_FALSE(ModelFile::read({}));
}

TEST(ModelFileTest, WhatIsReadFromDamagedFilesIsStillGood) {
    const auto file = two_squares();
    std::mt19937 random(8);
    int good = 0;
    for (int round = 0; round < 20'000; ++round) {
        auto changed = file;
        for (int i = 0; i <= round % 3; ++i) {
            changed[random() % changed.size()] = static_cast<std::byte>(random());
        }
        const auto read = ModelFile::read(changed);
        if (!read) {
            continue;
        }
        ++good;
        for (const auto* level : *read->table().levels()) {
            for (const auto corner : *level->corners()) {
                const auto material = level->points()->Get(corner)->material();
                const auto page = read->table().materials()->Get(material)->color().page();
                ASSERT_TRUE(page == ModelPack::Place::kNone || page < read->table().pages()->size());
            }
        }
    }
    EXPECT_GT(good, 1000);
}

TEST(ModelFileTest, NamesAFinePageForWhoeverWantsIt) {
    auto model = squares(2, 0.5F);
    const std::vector pictures{plain(1, 1024)[0], plain(2, 64)[1]};
    const auto pack = PackMaker::make(model, pictures);
    std::vector<Sha256::Digest> names(pack.pages.size());
    std::vector<std::optional<Sha256::Digest>> fine;
    for (std::size_t i = 0; i < names.size(); ++i) {
        names[i].fill(static_cast<std::uint8_t>(i + 1));
        const auto is_large = pack.pages[i].sizes.front().width == 1024;
        fine.push_back(is_large ? std::optional{Sha256::Digest{42}} : std::nullopt);
    }
    ASSERT_EQ(std::ranges::count(fine, std::optional{Sha256::Digest{42}}), 1);
    const auto bytes = ModelFile::write(model, pack, names, fine);
    const auto file = ModelFile::read(bytes);
    ASSERT_TRUE(file);
    const auto pages = file->facts(bytes).pages;
    ASSERT_EQ(pages.size(), names.size() + 1);
    EXPECT_EQ(pages.back(), (things::ModelPage{Sha256::Digest{42}, 1U << 20U}));

    // Only a page of 1024 points has one, and the list is as long as that of the pages.
    fine.assign(names.size(), Sha256::Digest{42});
    EXPECT_EQ(ModelFile::read(ModelFile::write(model, pack, names, fine)).has_value(), names.size() == 1);
    fine.assign(names.size() - 1, std::nullopt);
    EXPECT_EQ(ModelFile::read(ModelFile::write(model, pack, names, fine)).has_value(), fine.empty());
}

TEST(ModelFileTest, APageHasTheLengthOfItsSide) {
    EXPECT_EQ(ModelFile::page_bytes(1), 16U);
    EXPECT_EQ(ModelFile::page_bytes(128), 5'504U);
    EXPECT_EQ(ModelFile::page_bytes(1024), 349'568U);
}

}  // namespace
}  // namespace vw::scan
