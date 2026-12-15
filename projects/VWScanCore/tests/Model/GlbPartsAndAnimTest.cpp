#include <VWScanCore/Model/GlbReader.hpp>
#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWScanCore/Pack/PackMaker.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <numbers>
#include <string>
#include <vector>

namespace vw::scan {
namespace {

ByteBuffer make_glb_with_parts_and_anim() {
    // 2 triangles (one for CabinDoor, one for CyclicStick) + 2-keyframe rotation animation on CabinDoor.
    const float pos[18] = {
        0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 0.0F, 0.5F, 0.0F, 0.0F, 0.0F, 0.5F, 0.0F,
    };
    const float times[2] = {0.0F, 1.2F};
    const float h = std::numbers::pi_v<float> * 0.25F;
    const float rots[8] = {0.0F, 0.0F, 0.0F, 1.0F, 0.0F, std::sin(h), 0.0F, std::cos(h)};

    std::vector<std::uint8_t> bin;
    auto push = [&](const void* src, std::size_t n) {
        const auto off = bin.size();
        bin.resize(off + n);
        std::memcpy(bin.data() + off, src, n);
        return off;
    };
    const auto off_p0 = push(pos, 9 * sizeof(float));
    const auto off_p1 = push(pos + 9, 9 * sizeof(float));
    const auto off_t = push(times, sizeof(times));
    const auto off_r = push(rots, sizeof(rots));
    while (bin.size() % 4 != 0) bin.push_back(0);

    const std::string json =
        "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0,1]}],"
        "\"nodes\":["
        "{\"name\":\"CabinDoor\",\"mesh\":0,\"translation\":[0.5,0.2,0.1]},"
        "{\"name\":\"CyclicStick\",\"mesh\":1,\"translation\":[0.0,0.1,-0.3]}"
        "],"
        "\"meshes\":["
        "{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]},"
        "{\"primitives\":[{\"attributes\":{\"POSITION\":1}}]}"
        "],"
        "\"animations\":[{\"name\":\"OpenDoor\","
        "\"channels\":[{\"sampler\":0,\"target\":{\"node\":0,\"path\":\"rotation\"}}],"
        "\"samplers\":[{\"input\":2,\"output\":3,\"interpolation\":\"LINEAR\"}]}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":2,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\"},"
        "{\"bufferView\":3,\"componentType\":5126,\"count\":2,\"type\":\"VEC4\"}"
        "],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":" + std::to_string(off_p0) + ",\"byteLength\":36},"
        "{\"buffer\":0,\"byteOffset\":" + std::to_string(off_p1) + ",\"byteLength\":36},"
        "{\"buffer\":0,\"byteOffset\":" + std::to_string(off_t) + ",\"byteLength\":8},"
        "{\"buffer\":0,\"byteOffset\":" + std::to_string(off_r) + ",\"byteLength\":32}"
        "],"
        "\"buffers\":[{\"byteLength\":" + std::to_string(bin.size()) + "}]}";

    std::string padded = json;
    while (padded.size() % 4 != 0) padded.push_back(' ');

    const std::uint32_t total = static_cast<std::uint32_t>(12 + 8 + padded.size() + 8 + bin.size());
    ByteBuffer out(total);
    auto write32 = [&](std::size_t at, std::uint32_t v) { std::memcpy(out.data() + at, &v, 4); };
    std::memcpy(out.data(), "glTF", 4);
    write32(4, 2);
    write32(8, total);
    write32(12, static_cast<std::uint32_t>(padded.size()));
    write32(16, 0x4E4F534AU);
    std::memcpy(out.data() + 20, padded.data(), padded.size());
    const std::size_t bchunk = 20 + padded.size();
    write32(bchunk, static_cast<std::uint32_t>(bin.size()));
    write32(bchunk + 4, 0x004E4942U);
    std::memcpy(out.data() + bchunk + 8, bin.data(), bin.size());
    return out;
}

TEST(GlbPartsAndAnimTest, ReadsNamedPartsAndAnimationsAndRoundTripsModelFile) {
    const auto glb = make_glb_with_parts_and_anim();
    auto reading = GlbReader::read(glb);
    ASSERT_EQ(reading.trouble, ModelTrouble::kNone);
    auto& model = reading.model;
    ASSERT_EQ(model.parts.size(), 2U);
    EXPECT_EQ(model.levels.front().vertex_parts.size(), model.levels.front().points.size());
    ASSERT_EQ(model.animations.size(), 1U);
    EXPECT_EQ(model.animations[0].name, "OpenDoor");
    EXPECT_NEAR(model.animations[0].duration, 1.2F, 1e-4F);
    ASSERT_EQ(model.animations[0].tracks.size(), 1U);
    ASSERT_EQ(model.animations[0].tracks[0].rotations.size(), 2U);

    const auto pack = PackMaker::make(model, {});
    std::vector<Sha256::Digest> names(pack.pages.size());
    const auto bytes = ModelFile::write(model, pack, names);
    const auto read = ModelFile::read(bytes);
    ASSERT_TRUE(read.has_value());
    ASSERT_NE(read->table().parts(), nullptr);
    EXPECT_EQ(read->table().parts()->size(), 2U);
    ASSERT_NE(read->table().animations(), nullptr);
    ASSERT_EQ(read->table().animations()->size(), 1U);
    EXPECT_EQ(read->table().animations()->Get(0)->name()->str(), "OpenDoor");
    ASSERT_NE(read->table().levels()->Get(0)->vertex_parts(), nullptr);
    EXPECT_EQ(read->table().levels()->Get(0)->vertex_parts()->size(),
              read->table().levels()->Get(0)->points()->size());
}

}  // namespace
}  // namespace vw::scan
