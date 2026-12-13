#include <VWBot/Things/SampleTable.hpp>

#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWScanCore/Pack/PackMaker.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>

namespace vw::bot {
namespace {

using avatar::Vector3;
using files::FileKind;

/// A block from `low` to `high`, each side of which shows the whole picture.
void add_block(scan::Model::Level& level, const Vector3& low, const Vector3& high) {
    const auto size = high - low;
    const std::array<std::array<Vector3, 3>, 3> sides{{{Vector3{1, 0, 0}, {0, 1, 0}, {0, 0, 1}},
                                                       {Vector3{0, 1, 0}, {0, 0, 1}, {1, 0, 0}},
                                                       {Vector3{0, 0, 1}, {1, 0, 0}, {0, 1, 0}}}};
    const auto point = [&](const Vector3& share) {
        return Vector3{low.x + share.x * size.x, low.y + share.y * size.y, low.z + share.z * size.z};
    };
    for (const auto& [out, right, up] : sides) {
        for (const bool is_far : {false, true}) {
            const auto first = static_cast<std::uint32_t>(level.points.size());
            for (const auto& [u, v] : {std::pair{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}}) {
                level.points.push_back(point(out * (is_far ? 1.0F : 0.0F) + right * u + up * v));
                level.normals.push_back(out * (is_far ? 1.0F : -1.0F));
                level.picture_places.push_back({u, v});
            }
            const std::array<std::uint32_t, 6> corners = is_far ? std::array<std::uint32_t, 6>{0, 1, 2, 0, 2, 3}
                                                                : std::array<std::uint32_t, 6>{0, 2, 1, 0, 3, 2};
            for (const auto corner : corners) {
                level.corners.push_back(first + corner);
            }
        }
    }
}

scan::Model table() {
    constexpr float kWidth = 1.2F;
    constexpr float kDepth = 0.8F;
    constexpr float kHeight = 0.75F;
    constexpr float kLeg = 0.08F;
    constexpr float kTop = 0.05F;
    scan::Model model;
    auto& level = model.levels.emplace_back();
    add_block(level, {0, kHeight - kTop, 0}, {kWidth, kHeight, kDepth});
    for (const float x : {0.0F, kWidth - kLeg}) {
        for (const float z : {0.0F, kDepth - kLeg}) {
            add_block(level, {x, 0, z}, {x + kLeg, kHeight - kTop, z + kLeg});
        }
    }
    level.parts.push_back({0, level.corners.size(), 0});
    model.materials.emplace_back().color_picture = 0;
    return model;
}

/// Boards, lighter and darker in turn.
scan::Pixels wood() {
    constexpr std::uint32_t kSide = 64;
    scan::Pixels picture{kSide, kSide, {}};
    for (std::uint32_t i = 0; i < kSide * kSide; ++i) {
        const auto light = static_cast<std::uint8_t>(i / kSide / 16 % 2 == 0 ? 0 : 40);
        picture.points.push_back({static_cast<std::uint8_t>(150 + light), static_cast<std::uint8_t>(95 + light),
                                  static_cast<std::uint8_t>(50 + light), 255});
    }
    return picture;
}

/// Squares of 8 x 8 points of one colour each, in ASTC. The app packs finer.
ByteBuffer packed(const std::vector<scan::Pixels>& sizes) {
    constexpr std::uint32_t kBlock = 8;
    ByteBuffer file;
    for (const auto& size : sizes) {
        for (std::uint32_t y = 0; y < size.height; y += kBlock) {
            for (std::uint32_t x = 0; x < size.width; x += kBlock) {
                for (const auto start : {0xFC, 0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}) {
                    file.push_back(static_cast<std::byte>(start));
                }
                // The same byte twice is the same share of 65535 as once of 255.
                for (const auto share : size.points[y * size.width + x]) {
                    file.insert(file.end(), 2, static_cast<std::byte>(share));
                }
            }
        }
    }
    return file;
}

client::FileLink::Sending sending(ByteBuffer bytes, FileKind kind) {
    return {Sha256::of(bytes), kind, std::make_shared<const ByteBuffer>(std::move(bytes))};
}

}  // namespace

SampleTable SampleTable::make() {
    auto model = table();
    const std::vector pictures{wood()};
    const auto pack = scan::PackMaker::make(model, pictures);
    SampleTable made;
    std::vector<Sha256::Digest> names;
    for (const auto& page : pack.pages) {
        made.files.push_back(sending(packed(page.sizes), FileKind::Page));
        names.push_back(made.files.back().hash);
    }
    made.files.push_back(sending(scan::ModelFile::write(model, pack, names), FileKind::Model));
    const auto& bytes = *made.files.back().content;
    const auto file = scan::ModelFile::read(bytes);
    if (!file) {
        throw std::logic_error("the table of the story is not a model");
    }
    made.form = file->facts(bytes).form;
    return made;
}

}  // namespace vw::bot
