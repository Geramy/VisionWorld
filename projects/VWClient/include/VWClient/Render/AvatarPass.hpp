#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Render/BodyWorkshop.hpp>
#include <VWClient/Render/FigureLevel.hpp>
#include <VWClient/Render/PeoplePass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/PlacedAvatar.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/SkinWorkshop.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/Look/OwnFigure.hpp>
#include <VWClientCore/Look/ShownFigure.hpp>
#include <VWClientCore/Movement/ThingsInTheWay.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWClientCore/World/SceneFollower.hpp>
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

    /// So many have the body that they gave themselves, as each takes more than a megabyte.
    static constexpr std::size_t kMostOwnBodies = 40;

    AvatarPass(const PipelineFactory& factory, id<MTLDevice> device);

    struct Moment {
        simd_float3 eye;
        const ViewBounds& bounds;
        const VWSceneUniforms& scene;
        FrameMemory& memory;
        /// When the player sees the frame, in seconds.
        double shown_at;
        /// Null while the player does not change their look.
        const ShownFigure* own = nullptr;
        /// Null while the player does not see their own body.
        const OwnFigure* body = nullptr;
        /// What people can stand on beside the land. Null for nothing.
        const ThingsInTheWay* things = nullptr;
        GraphicsChoice graphics{};
        /// What others painted on themselves. Null where only the player is shown.
        std::shared_ptr<ImportedSkins> skins{};
        bool has_fine_details = true;
        /// So many pixels cover a metre that is one metre away.
        float pixels_per_metre = DetailLevel::kPixelsPerMetre;
    };
    /// Before the picture.
    void prepare(id<MTLCommandBuffer> commands, std::span<const AvatarPose> poses,
                 const WorldGround& ground, const Moment& moment);
    /// All that is solid.
    void encode(id<MTLRenderCommandEncoder> encoder, bool is_painted) const;
    /// On the ground, once all that is solid is drawn.
    void encode_shadows(id<MTLRenderCommandEncoder> encoder) const;
    /// Brows, lashes and the ends of hair, which blend with what is behind them.
    void encode_soft(id<MTLRenderCommandEncoder> encoder, bool is_painted) const;

    /// True when it is decided whether people or simple figures are drawn.
    [[nodiscard]] bool has_looked_for_people() const { return people_.has_looked(); }

    /// Everyone there since the last prepare() except the player, nearest first.
    [[nodiscard]] std::span<const PlacedAvatar> placed() const {
        return std::span{placed_}.subspan(has_body_ ? 1 : 0);
    }
    /// Null until the people have been read.
    [[nodiscard]] PeopleNotes notes() const { return people_.notes(); }

private:
    [[nodiscard]] static VWAvatar place_on_land(const AvatarPose& pose, const WorldGround& ground,
                                                const ThingsInTheWay* things);
    void place_body(const OwnFigure& body, const WorldGround& ground,
                    const ThingsInTheWay* things);
    /// Fills `placed_`, nearest first, so that the player's own body is the first of all.
    void place(std::span<const AvatarPose> poses, const WorldGround& ground, const Moment& moment);
    void dress_nearest(const std::shared_ptr<ImportedSkins>& skins);
    void draw_figures(id<MTLRenderCommandEncoder> encoder) const;

    void draw_companions(id<MTLRenderCommandEncoder> encoder) const;

    id<MTLRenderPipelineState> figure_pipeline_;
    id<MTLRenderPipelineState> companion_pipeline_;
    id<MTLRenderPipelineState> shadow_pipeline_;
    id<MTLDepthStencilState> figure_depth_;
    id<MTLDepthStencilState> shadow_depth_;
    FrameMemory::Place avatars_;
    std::array<FigureLevel, 3> levels_;
    PeoplePass people_;
    SceneFollower scene_;
    BodyWorkshop workshop_;
    SkinWorkshop skins_;
    std::vector<PlacedAvatar> placed_;
    /// As they came, and in which order they go into `placed_`.
    std::vector<PlacedAvatar> unsorted_;
    std::vector<PlacedAvatar*> nearest_first_;
    bool has_people_ = false;
    bool has_body_ = false;
    bool has_shadows_ = true;
};

}  // namespace vw::client
