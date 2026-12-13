#pragma once

#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Performance/RouteHud.hpp>
#include <VWClient/Performance/RouteLand.hpp>
#include <VWClient/Performance/RouteSigns.hpp>
#include <VWClient/Performance/RouteStop.hpp>
#include <VWClient/Render/EdgeShadePass.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClient/Render/FrameParts.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ScenePasses.hpp>

#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace vw::client {

/// Draws a stop of the route for two eyes, as WorldRenderer does, but to memory. It needs
/// no headset.
class RoutePicture {
public:
    using Size = EyeTargets::Size;

    /// `resources` is the folder that holds the pictures of the ground.
    RoutePicture(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, Size size);

    /// `shown_at` is in seconds and only moves the people. Pictures with the same time are
    /// the same.
    void encode(id<MTLCommandBuffer> commands, const RouteStop& stop, FrameParts parts,
                double shown_at = 0.0);

    /// What a heavy load has more than a stop. All of it must outlive the pictures.
    struct Extras {
        /// In place of the town around the stop.
        const ThingsMoment* town = nullptr;
        ImportedModels* models = nullptr;
        std::shared_ptr<ImportedSkins> skins{};
        /// Of the people, in turn.
        std::span<const std::shared_ptr<const avatar::AvatarLook>> looks{};
    };
    /// From the next picture on.
    void add(Extras extras) { extras_ = std::move(extras); }

    /// From the next picture on.
    void choose(const GraphicsChoice& graphics) { graphics_ = graphics; }

    /// Where the next pictures write down how long corners and pixels took.
    void stamp(const PassStamps& stamps) { stamps_ = stamps; }

    [[nodiscard]] const EyeTargets& targets() const { return targets_; }

    /// They are read on another thread, and simple figures stand in for them until then. After
    /// choose() draw once before.
    void wait_for_people() const;

private:
    [[nodiscard]] const WorldGround& ground_of(const RouteStop& stop) const;
    [[nodiscard]] static std::vector<AvatarPose> people_at(const RouteStop& stop);

    Size size_;
    EyeTargets targets_;
    PassStamps stamps_;
    PipelineFactory pipelines_;
    GroundTextures ground_textures_;
    GroundTextures even_ground_;
    WorldGround built_in_;
    WorldGround server_land_;
    WorldGround far_land_;
    FrameMemory memory_;
    ScenePasses scene_;
    GraphicsChoice graphics_ = GraphicsSettings::usual();
    const RouteStop* last_stop_ = nullptr;
    id<MTLCommandBuffer> last_commands_ = nil;
    ThingsMoment town_;
    Extras extras_;
    EdgeShadePass edge_shade_;
    RouteHud hud_;
    RouteSigns signs_;
};

}  // namespace vw::client
