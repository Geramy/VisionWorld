#pragma once

#include <VWScanCore/Model/Model.hpp>
#include <VWScanCore/Pack/ModelPack.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Things/ImportLimits.hpp>
#include <VWShared/Things/ModelFacts.hpp>

#include <VWSchemas/models/ModelFile_generated.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

namespace vw::scan {

/// A model as it is kept and sent: everything but its pages of pictures, which are files of
/// their own that it names by their content. A stranger may have written it.
class ModelFile {
public:
    struct Limits {
        std::size_t triangles = things::ImportLimits::kTriangles;
        std::size_t levels = 6;
        std::size_t pages = things::ImportLimits::kPages;
        std::size_t materials = things::ImportLimits::kMaterials;
        float longest_side_metres = things::ImportLimits::kLongestMillimetres / 1'000.0F;
    };

    /// `pack` is what PackMaker made for `model`, and `names` are those of its pages. `fine` are
    /// those of the fine pages: none, or one for each page that may be empty.
    [[nodiscard]] static ByteBuffer write(const Model& model, const ModelPack& pack,
                                          std::span<const Sha256::Digest> names,
                                          std::span<const std::optional<Sha256::Digest>> fine = {});

    /// Nothing unless every number in it is good.
    [[nodiscard]] static std::optional<ModelFile> read(ByteView bytes, const Limits& limits);
    [[nodiscard]] static std::optional<ModelFile> read(ByteView bytes) { return read(bytes, {}); }

    /// How long the file of a page is.
    [[nodiscard]] static std::size_t page_bytes(std::uint32_t side);
    /// How long the file of a fine page is, which has no smaller sizes.
    [[nodiscard]] static std::size_t fine_page_bytes(std::uint32_t side);
    static constexpr std::uint32_t kFineSide = 2048;

    [[nodiscard]] const wire::ModelFile& table() const { return content_.table(); }
    /// `bytes` are those that this was read from.
    [[nodiscard]] things::ModelFacts facts(ByteView bytes) const;

private:
    using Content = packets::TablePayload<wire::ModelFile>;

    explicit ModelFile(Content content) : content_(std::move(content)) {}

    Content content_;
};

}  // namespace vw::scan
