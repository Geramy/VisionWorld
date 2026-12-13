#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Render/FigureLevel.hpp>
#include <VWClient/Render/PeoplePass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/PlacedAvatar.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/Look/ShownFigure.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <vector>

namespace vw::client {

/// Draws the other players, each standing on the land with a soft shadow. Until the people
/// have been read, and in an app without any, simple figures stand there.
class AvatarPass {
public:
    /// As many as the server shows. When there are more, the furthest are left out.
    static constexpr std::size_t kMaxAvatars = packets::VWAvatarsPacket::kMaxInView;

    AvatarPass(const PipelineFactory& factory, id<MTLDevice> device);

    struct Moment {
        simd_float3 eye;
        const ViewBounds& bounds;
        const VWSceneUniforms& scene;
        /// The memory that this frame may write; see SceneUniformRing.
        std::size_t slot;
        /// When the player sees the frame, in seconds.
        double shown_at;
        /// Null while the player does not change their look.
        const ShownFigure* own = nullptr;
    };
    /// Before the picture.
    void prepare(id<MTLCommandBuffer> commands, std::span<const AvatarPose> poses,
                 const WorldGround& ground, const Moment& moment);
    void encode(id<MTLRenderCommandEncoder> encoder) const;

    /// True when it is decided whether people or simple figures are drawn.
    [[nodiscard]] bool has_looked_for_people() const { return people_.has_looked(); }

    /// Everyone there since the last prepare(), nearest first.
    [[nodiscard]] std::span<const PlacedAvatar> placed() const { return placed_; }
    /// Null until the people have been read.
    [[nodiscard]] PeopleNotes notes() const { return people_.notes(); }

private:
    [[nodiscard]] static VWAvatar place_on_land(const AvatarPose& pose,
                                                const WorldGround& ground);
    /// Fills `placed_`, nearest first.
    void place(std::span<const AvatarPose> poses, const WorldGround& ground, const Moment& moment);
    void draw_shadows(id<MTLRenderCommandEncoder> encoder) const;
    void draw_figures(id<MTLRenderCommandEncoder> encoder) const;

    id<MTLRenderPipelineState> figure_pipeline_;
    id<MTLRenderPipelineState> shadow_pipeline_;
    id<MTLDepthStencilState> figure_depth_;
    id<MTLDepthStencilState> shadow_depth_;
    id<MTLBuffer> avatars_;
    std::array<FigureLevel, 3> levels_;
    PeoplePass people_;
    std::vector<PlacedAvatar> placed_;
    std::size_t slot_ = 0;
    bool has_people_ = false;
};

}  // namespace vw::client
