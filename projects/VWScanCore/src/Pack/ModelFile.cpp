#include <VWScanCore/Pack/ModelFile.hpp>

#include "ModelFileCheck.hpp"
#include "ModelFileWriter.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace vw::scan {

ByteBuffer ModelFile::write(const Model& model, const ModelPack& pack, std::span<const Sha256::Digest> names,
                            std::span<const std::optional<Sha256::Digest>> fine) {
    const ModelFileWriter writer{model, pack};
    flatbuffers::FlatBufferBuilder builder;
    std::vector<wire::ModelPage> pages;
    for (std::size_t i = 0; i < pack.pages.size(); ++i) {
        const auto side = static_cast<std::uint16_t>(pack.pages[i].sizes.front().width);
        pages.emplace_back(names[i], side, static_cast<std::uint8_t>(pack.pages[i].is_color ? 1 : 0));
    }
    std::vector<wire::ModelPage> fine_pages;
    for (std::size_t i = 0; i < fine.size(); ++i) {
        fine_pages.emplace_back(fine[i].value_or(Sha256::Digest{}),
                                static_cast<std::uint16_t>(fine[i] ? kFineSide : 0), pages[i].is_color());
    }
    std::vector<wire::ModelMaterial> materials;
    for (std::size_t i = 0; i < pack.materials.size(); ++i) {
        materials.push_back(writer.material(i));
    }
    std::vector<flatbuffers::Offset<wire::ModelLevel>> levels;
    for (const auto& from : model.levels) {
        const auto level = writer.level(from);
        const auto vp = level.vertex_parts.empty() ? 0 : builder.CreateVector(level.vertex_parts);
        levels.push_back(wire::CreateModelLevel(builder, builder.CreateVectorOfStructs(level.points),
                                                builder.CreateVector(level.corners),
                                                builder.CreateVectorOfStructs(level.groups), level.triangle_area, vp));
    }
    flatbuffers::Offset<flatbuffers::Vector<flatbuffers::Offset<wire::ModelPart>>> parts_vec = 0;
    if (!model.parts.empty()) {
        std::vector<flatbuffers::Offset<wire::ModelPart>> parts;
        parts.reserve(model.parts.size());
        for (const auto& p : model.parts) {
            const auto piv = writer.unit_pivot(p.pivot);
            parts.push_back(wire::CreateModelPart(builder, builder.CreateString(p.name),
                                                  builder.CreateVector(piv.data(), piv.size())));
        }
        parts_vec = builder.CreateVector(parts);
    }
    flatbuffers::Offset<flatbuffers::Vector<flatbuffers::Offset<wire::ModelAnimation>>> anims_vec = 0;
    if (!model.animations.empty()) {
        std::vector<flatbuffers::Offset<wire::ModelAnimation>> anims;
        for (const auto& anim : model.animations) {
            std::vector<flatbuffers::Offset<wire::ModelAnimTrack>> tracks;
            for (const auto& tr : anim.tracks) {
                std::vector<float> flat_t;
                for (const auto& d : tr.translations) {
                    const auto ud = writer.unit_delta(d);
                    flat_t.insert(flat_t.end(), ud.begin(), ud.end());
                }
                std::vector<float> flat_r;
                for (const auto& q : tr.rotations) {
                    flat_r.insert(flat_r.end(), q.begin(), q.end());
                }
                tracks.push_back(wire::CreateModelAnimTrack(
                    builder, tr.part, builder.CreateVector(tr.times),
                    flat_t.empty() ? 0 : builder.CreateVector(flat_t),
                    flat_r.empty() ? 0 : builder.CreateVector(flat_r)));
            }
            anims.push_back(wire::CreateModelAnimation(builder, builder.CreateString(anim.name), anim.duration,
                                                       builder.CreateVector(tracks)));
        }
        anims_vec = builder.CreateVector(anims);
    }
    const auto root =
        wire::CreateModelFile(builder, &writer.box(), builder.CreateVectorOfStructs(pages),
                              builder.CreateVectorOfStructs(materials), builder.CreateVector(levels),
                              fine.empty() ? 0 : builder.CreateVectorOfStructs(fine_pages), parts_vec, anims_vec);
    ByteBuffer bytes;
    Content::append(builder, root, bytes);
    return bytes;
}

std::optional<ModelFile> ModelFile::read(ByteView bytes, const Limits& limits) {
    auto content = Content::parse(bytes);
    if (!content || !ModelFileCheck::is_good(content->table(), limits)) {
        return std::nullopt;
    }
    return ModelFile{std::move(*content)};
}

things::ModelFacts ModelFile::facts(ByteView bytes) const {
    constexpr float kMillimetres = 1'000.0F;
    const auto& size = *table().box()->size();
    const auto side = [&](unsigned axis) {
        return static_cast<std::int32_t>(std::lround(size.Get(axis) * kMillimetres));
    };
    things::ModelFacts facts{.form = {.file = Sha256::of(bytes),
                                      .bytes = static_cast<std::uint32_t>(bytes.size()),
                                      .triangles = table().levels()->Get(0)->corners()->size() / 3,
                                      .made = {.x = side(0), .y = side(1), .z = side(2)}},
                             .materials = table().materials()->size()};
    const auto add = [&](const wire::ModelPage& page, std::size_t length) {
        things::ModelPage read{.bytes = static_cast<std::uint32_t>(length)};
        std::ranges::copy(*page.name(), read.file.begin());
        facts.pages.push_back(read);
    };
    for (const auto* page : *table().pages()) {
        add(*page, page_bytes(page->side()));
    }
    for (std::uint32_t i = 0; table().fine_pages() != nullptr && i < table().fine_pages()->size(); ++i) {
        if (const auto* fine = table().fine_pages()->Get(i); fine->side() != 0) {
            add(*fine, fine_page_bytes(fine->side()));
        }
    }
    return facts;
}

std::size_t ModelFile::page_bytes(std::uint32_t side) {
    std::size_t bytes = 0;
    for (; side > 0; side /= 2) {
        bytes += fine_page_bytes(side);
    }
    return bytes;
}

std::size_t ModelFile::fine_page_bytes(std::uint32_t side) {
    constexpr std::size_t kBlock = 8;
    constexpr std::size_t kBlockBytes = 16;
    const auto blocks = (side + kBlock - 1) / kBlock;
    return blocks * blocks * kBlockBytes;
}

}  // namespace vw::scan
