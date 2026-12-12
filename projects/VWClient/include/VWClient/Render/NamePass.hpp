#pragma once

#include <VWClient/Names/NameInk.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/PlacedAvatar.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/Names/NameShelf.hpp>
#include <VWClientCore/View/PlateCover.hpp>

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace vw::client {

/// Draws the names of the people nearby above their heads.
class NamePass {
public:
    /// More would cover each other.
    static constexpr std::size_t kMaxNames = 48;

    /// What the player sees this frame.
    struct Sight {
        const simd_float4x4& world_from_head;
        /// Of both eyes together.
        const ViewBounds& bounds;
        /// In the world, like the names.
        const PlateCover& cover;
        /// The memory that this frame may write; see SceneUniformRing.
        std::size_t slot;
    };

    NamePass(const PipelineFactory& factory, id<MTLDevice> device);

    /// `people` come nearest first.
    void encode(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedAvatar> people,
                const Sight& sight);

private:
    /// Enough to keep those who come and go at the edge of sight.
    static constexpr std::size_t kPictures = kMaxNames * 2;

    void add_tag(const PlacedAvatar& person, const Sight& sight);
    [[nodiscard]] std::optional<std::size_t> picture_of(const std::string& name);

    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    id<MTLBuffer> buffer_;
    NameInk ink_;
    NameShelf shelf_;
    std::array<float, kPictures> used_widths_{};
    std::vector<VWNameTag> tags_;
    std::size_t written_ = 0;
};

}  // namespace vw::client
