#pragma once

#include <VWClient/Models/ModelDrawing.hpp>
#include <VWScanCore/Model/Model.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <utility>

namespace vw::client {

/// Brings a model with its pictures to the graphics chip. Takes a while, so call it on a thread
/// that nobody waits for.
class ModelUpload {
public:
    [[nodiscard]] static std::shared_ptr<const ModelDrawing> run(id<MTLDevice> device,
                                                                 const scan::Model& model);

private:
    ModelUpload(id<MTLDevice> device, const scan::Model& model);

    [[nodiscard]] ModelDrawing::Level level(const scan::Model::Level& from) const;
    [[nodiscard]] ModelDrawing::Material material(const scan::Model::Material& from);
    /// Each picture is there once for each use: colours are stored as a screen shows them.
    [[nodiscard]] id<MTLTexture> picture(std::optional<std::uint32_t> number, bool is_color);
    void make_smaller_copies();

    id<MTLDevice> device_;
    const scan::Model& model_;
    std::size_t longest_side_;
    id<MTLTexture> blank_;
    std::map<std::pair<std::uint32_t, bool>, id<MTLTexture>> pictures_;
};

}  // namespace vw::client
