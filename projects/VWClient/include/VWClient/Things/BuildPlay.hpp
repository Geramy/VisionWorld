#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Models/ImportedModels.hpp>
#include <VWClient/Models/ImportedSkins.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClient/Options/Offer.hpp>
#include <VWClient/Options/OptionsLink.hpp>
#include <VWClient/Render/WorldMoment.hpp>
#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/Ownership/LandLink.hpp>
#include <VWClientCore/Scripting/ScriptLink.hpp>
#include <VWClientCore/Things/PartHandControl.hpp>
#include <VWClientCore/Things/SeatedPose.hpp>
#include <VWClientCore/Things/SolidThings.hpp>
#include <VWClientCore/Things/ThingAnimBook.hpp>
#include <VWClientCore/Things/ThingDesk.hpp>
#include <VWLoose/Things/ModelMeshBank.hpp>

#import <Metal/Metal.h>

#include <memory>
#include <optional>
#include <span>

namespace vw::client {

/// Lets the player build during a visit: with the options of what they look at, and with the
/// shapes that they pick on the page of the hammer.
class BuildPlay {
public:
    /// All must outlive this.
    BuildPlay(HandReader& hands, OptionsLink& options, WorldConnection& connection, id<MTLDevice> device);

    /// Call it once a frame, before options and walking read the hands. Nobody holds anything
    /// `is_paused`, as while a page of the menu is open.
    void update(const ThingDesk::Scene& scene, const WorldGround& ground, bool is_paused,
                float seconds, PlayerId me = PlayerId{}, std::span<const ShownThing> loose = {});
    /// Quick-tap script interaction menu ready to pop up without clicking and holding.
    [[nodiscard]] std::optional<Offer> take_quick_menu() { return std::exchange(quick_menu_, std::nullopt); }
    /// Live scene pose of the seat currently occupied by `me`, if any.
    [[nodiscard]] std::optional<SeatedPose> seated_pose(PlayerId me, const Scene& scene,
                                                        std::span<const ShownThing> loose) const {
        return find_seated_pose(me, anims_, desk_.moment(), scene, loose);
    }
    /// Asks the server to stand up from `thing`.
    void request_stand(ThingId thing) {
        if (scripts_) { scripts_->click_part({.thing = thing, .action = "stand"}); }
    }

    /// The scene begins somewhere else.
    void carry(const SceneMove& move) { solid_.carry(move); }

    /// What people built around the player, as they see it now.
    [[nodiscard]] const ThingsMoment& things() const { return desk_.moment(); }
    /// Decoded triangle meshes for imported models (used for mesh-accurate walking, raycasting, and Edit Mode stats).
    [[nodiscard]] const loose::ModelMeshBank* meshes() const { return meshes_.get(); }
    [[nodiscard]] ThingDesk& desk() { return desk_; }
    /// The same for whoever walks. It stays the same one.
    [[nodiscard]] const ThingsInTheWay& in_the_way() const { return solid_.in_the_way(); }
    /// All of it, with the looks of what was imported. This must outlive the picture.
    void show_in(WorldMoment& moment) const {
        moment.things = &things();
        moment.in_the_way = &in_the_way();
        moment.models = models_.get();
        moment.anims = &anims_;
        moment.meshes = meshes_.get();
        moment.anim_time_sec = clock_sec_;
        moment.skins = skins_;
    }

private:
    /// Near enough to look at from above, and not in the way.
    static constexpr float kAheadMetres = 3.0F;
    struct PendingClick {
        std::uint32_t pinch = 0;
        Ray ray{};
        float x = 0.0F;
        float y = 0.0F;
        float z = 0.0F;
        float held = 0.0F;
        bool moved = false;
    };

    void build(const Scene& scene, const BuildWish& wish, const wire::WorldPosition& spot);
    void update_object_editor();
    void watch_part_click(const ThingDesk::Scene& scene, bool is_paused, float seconds,
                          PlayerId me, std::span<const ShownThing> loose);
    [[nodiscard]] Offer make_script_menu(const ThingSight::Hit& hit, const Ray& ray, PlayerId me);
    [[nodiscard]] static wire::WorldPosition ahead(const ThingDesk::Scene& scene,
                                                   const WorldGround& ground);

    HandReader& hands_;
    OptionsLink& options_;
    LandLink& land_;
    std::shared_ptr<ScriptLink> scripts_;
    ThingDesk desk_;
    std::shared_ptr<loose::ModelMeshBank> meshes_;
    ThingAnimBook anims_;
    PartHandControl part_controls_;
    SolidThings solid_;
    double clock_sec_ = 0.0;
    std::optional<PendingClick> pending_click_;
    std::optional<Offer> quick_menu_;
    /// Elsewhere, as this lives on the small stack of the drawing thread.
    std::unique_ptr<ImportedModels> models_;
    std::shared_ptr<ImportedSkins> skins_;
};

}  // namespace vw::client
