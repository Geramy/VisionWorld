#pragma once

#include <VWClient/Land/BorderPass.hpp>
#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Models/ImportedSkins.hpp>
#include <VWClient/Models/PreviewPass.hpp>
#include <VWClient/Render/AvatarPass.hpp>
#include <VWClient/Render/KeptCloudPictures.hpp>
#include <VWClient/Render/FarLandPass.hpp>
#include <VWClient/Render/FrameParts.hpp>
#include <VWClient/Render/GroundNoise.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/KeptGroundPictures.hpp>
#include <VWClient/Render/LandPass.hpp>
#include <VWClient/Render/NamePass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SkyPass.hpp>
#include <VWClient/Render/SpeechPass.hpp>
#include <VWClient/Render/TerrainPass.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClient/Render/WaterPass.hpp>
#include <VWClient/Things/ThingPass.hpp>
#include <VWClientCore/Graphics/GraphicsChoice.hpp>
#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/View/PlateCover.hpp>
#include <VWClientCore/World/Scene.hpp>

#include <cstddef>
#include <span>

namespace vw::client {

/// Draws the world: land, people, sky, water, names and speech, but nothing that hangs in the view.
class ScenePasses {
public:
    /// What there is.
    struct Scene {
        std::span<const AvatarPose> people;
        const WorldGround& ground;
        const GroundTextures& ground_textures;
        /// What the people say. May be null.
        SpeechBoard* speech = nullptr;
        /// Null while the player does not change their look.
        const ShownFigure* own_figure = nullptr;
        /// Null for someone who does not see their own body.
        const OwnFigure* own_body = nullptr;
        /// To light up. May be null.
        LandBorders::Steps borders{};
        /// Where the player walks to. May be null.
        LandBorders::Steps goal_mark{};
        /// What people built. May be null.
        const ThingsMoment* things = nullptr;
        /// Physically simulated loose things around the player.
        std::span<const ShownThing> loose{};
        /// How imported ones look. May be null.
        ImportedModels* models = nullptr;
        /// Active named-part animations and decoded model meshes for GPU part animation.
        const ThingAnimBook* anims = nullptr;
        const loose::ModelMeshBank* meshes = nullptr;
        double anim_time_sec = 0.0;
        /// What others painted on themselves. May be null.
        std::shared_ptr<ImportedSkins> skins{};
        /// The same for whoever stands on it. May be null.
        const ThingsInTheWay* in_the_way = nullptr;
        /// A file that the player may import. May be null.
        const PreviewMoment* preview = nullptr;
        /// Where the middle of the drawn world is.
        client::Scene scene{};
        FrameParts parts = FrameParts::all();
        FrameParts painted = FrameParts::none();
        GraphicsChoice graphics{};
    };
    /// From where and when it is seen.
    struct Sight {
        const VWSceneUniforms& uniforms;
        const ViewBounds& bounds;
        simd_float4x4 world_from_head;
        /// What is near to it is drawn finest.
        simd_float3 eye;
        /// How many pixels lie above one another in the picture of an eye, where it is finest.
        float pixels_high;
        /// So many times as fine as that people are drawn.
        float finer_people = 1.0F;
        std::size_t eye_count;
        FrameMemory& memory;
        double shown_at;
    };

    ScenePasses(const PipelineFactory& factory, id<MTLDevice> device);

    /// Before the picture.
    void prepare(id<MTLCommandBuffer> commands, const Scene& scene, const Sight& sight);
    /// Works out a little more of the look of the ground around the player. prepare() does that
    /// too. True when all of it is there.
    bool keep_ground(id<MTLCommandBuffer> commands, const Scene& scene, const Sight& sight);

    /// With the uniforms bound. Names and speech fade behind `cover`.
    void encode(id<MTLRenderCommandEncoder> encoder, const Scene& scene, const Sight& sight,
                PlateCover& cover);

    /// The land that is there without a server.
    [[nodiscard]] const TerrainPass& built_in() const { return terrain_; }
    [[nodiscard]] const AvatarPass& avatars() const { return avatars_; }

private:
    [[nodiscard]] static SceneView view_from(const Sight& sight);

    KeptCloudPictures clouds_;
    GroundNoise ground_noise_;
    KeptGroundPictures kept_ground_;
    TerrainPass terrain_;
    LandPass land_;
    FarLandPass far_land_;
    AvatarPass avatars_;
    ThingPass things_;
    SkyPass sky_;
    WaterPass water_;
    BorderPass borders_;
    BorderPass goal_mark_;
    PreviewPass preview_;
    NamePass names_;
    SpeechPass speech_;
};

}  // namespace vw::client
