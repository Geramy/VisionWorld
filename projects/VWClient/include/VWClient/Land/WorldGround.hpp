#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/FarLand.hpp>
#include <VWClient/Land/PlacedPatch.hpp>
#include <VWClient/Terrain/PreviewGround.hpp>
#include <VWClientCore/Land/LandGround.hpp>
#include <VWClientCore/Land/LandScene.hpp>
#include <VWClientCore/World/SceneMove.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// The ground that is drawn: the app's own land until the server's has arrived around the
/// player, and the server's from then on, also while the connection is lost. Before any is
/// there, the player is in the dark.
class WorldGround : public IGround<WorldGround> {
public:
    WorldGround() = default;
    /// Before any visit.
    explicit WorldGround(const Scene& scene) : scene_(scene) {}

    /// Hands over newer land. It is shown as soon as it reaches all around the player.
    void offer(std::shared_ptr<const DrawnLand> land) { waiting_ = std::move(land); }

    /// Hands over newer land that is only seen from afar.
    void offer(std::shared_ptr<const FarLand> land) {
        far_ = std::move(land);
        ++land_number_;
    }

    /// Goes to the place of another visit, where everything is measured in `scene`. Its
    /// land is shown once it has arrived.
    void leave_for(std::uint32_t visit, const Scene& scene) {
        visit_ = visit;
        shown_ = nullptr;
        show_in(scene);
    }

    /// The same ground in a scene that begins somewhere else.
    void carry(const SceneMove& move) { show_in(move.now()); }

    /// Call once a frame with the player's place. True when the player now stands on
    /// other land than before.
    bool update(const wire::WorldPosition& here);

    /// The server's land or the app's own. Null while there is none.
    [[nodiscard]] const DrawnLand* server_land() const { return shown_.get(); }

    /// The terrain of the land the ground stands on, for the loose world. Null while there is none.
    [[nodiscard]] const TerrainMap* terrain() const {
        const auto* land = server_land();
        return land ? &land->land.chunks : nullptr;
    }

    /// The pieces of server_land() in this scene.
    [[nodiscard]] std::span<const PlacedPatch> placed_land() const { return placed_; }

    /// Where the pieces of both lie.
    [[nodiscard]] LandScene scene() const { return LandScene{scene_}; }
    /// Another one after each change of scene().
    [[nodiscard]] std::uint32_t scene_number() const { return scene_number_; }
    /// Null before any has arrived.
    [[nodiscard]] const FarLand* far_land() const { return far_.get(); }

    /// Counts up whenever server_land(), far_land() or scene() changes.
    [[nodiscard]] std::uint64_t land_number() const { return land_number_; }

private:
    friend IGround<WorldGround>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const {
        return shown_ ? ground_.at(x, z) : built_in_.at(x, z);
    }
    [[nodiscard]] std::optional<float> do_height_at(float x, float z) const {
        return shown_ ? ground_.height_at(x, z) : built_in_.height_at(x, z);
    }
    [[nodiscard]] std::uint64_t do_number() const { return land_number_; }
    [[nodiscard]] float do_sea_level() const {
        return shown_ ? ground_.sea_level() : built_in_.sea_level();
    }
    [[nodiscard]] float do_water_at(float x, float z) const {
        return shown_ ? ground_.water_at(x, z) : built_in_.water_at(x, z);
    }

    void show_in(const Scene& scene) {
        scene_ = scene;
        ++scene_number_;
        place_land();
    }
    void place_land() {
        ++land_number_;
        ground_ = shown_ ? LandGround{shown_->land.chunks, scene_} : LandGround{};
        if (shown_) {
            ground_.keep_areas();
        }
        placed_ = shown_ ? PlacedPatch::all_of(*shown_, scene()) : std::vector<PlacedPatch>{};
    }

    std::uint32_t visit_ = 0;
    std::uint64_t land_number_ = 1;
    Scene scene_;
    std::uint32_t scene_number_ = 0;
    PreviewGround built_in_;
    std::shared_ptr<const DrawnLand> shown_;
    /// Of what is shown.
    LandGround ground_;
    std::vector<PlacedPatch> placed_;
    std::shared_ptr<const DrawnLand> waiting_;
    std::shared_ptr<const FarLand> far_;
};

}  // namespace vw::client
