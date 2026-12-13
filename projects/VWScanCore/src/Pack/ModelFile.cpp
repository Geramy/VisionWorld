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
        levels.push_back(wire::CreateModelLevel(builder, builder.CreateVectorOfStructs(level.points),
                                                builder.CreateVector(level.corners),
                                                builder.CreateVectorOfStructs(level.groups), level.triangle_area));
    }
    const auto root =
        wire::CreateModelFile(builder, &writer.box(), builder.CreateVectorOfStructs(pages),
                              builder.CreateVectorOfStructs(materials), builder.CreateVector(levels),
                              fine.empty() ? 0 : builder.CreateVectorOfStructs(fine_pages));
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
