#pragma once

#include <VWClientCore/Movement/ThingsInTheWay.hpp>
#include <VWClientCore/Things/ThingAnimBook.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWClientCore/World/SceneMove.hpp>
#include <VWLoose/Things/PlacedShapes.hpp>
#include <VWPhysics/World/WorldState.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace vw::client {

/// The things that people built around the player, so that nobody walks through them. What
/// the player is just changing lets them through until the server has agreed.
class SolidThings {
public:
    SolidThings();

    /// Supplies decoded `.vwmodel` triangle meshes so imported models collide by actual mesh BVH.
    void set_meshes(std::shared_ptr<loose::ModelMeshBank> bank) {
        shapes_.set_meshes(std::move(bank));
    }
    /// Supplies per-thing disabled-part collision masks (e.g., an open cockpit door).
    void set_anims(const ThingAnimBook* anims) { anims_ = anims; }

    /// Call it once a frame. Puts what is new into place, a part of it in each frame.
    void follow(const ThingsMoment& things, const Scene& scene);
    /// The scene begins somewhere else. The things stay, so whoever stands on one does too.
    void carry(const SceneMove& move) { in_the_way_.see_from(move.now()); }

    /// For whoever walks. It stays the same one.
    [[nodiscard]] const ThingsInTheWay& in_the_way() const { return in_the_way_; }
    /// False while there is more to put into place.
    [[nodiscard]] bool is_complete() const { return is_complete_; }

private:
    /// How much is put into place in a frame, where a hull costs as much as many boxes.
    static constexpr std::size_t kMostInAFrame = 100;
    static constexpr std::size_t kMostHullsInAFrame = 4;

    struct Solid {
        things::Thing thing;
        /// Empty for what the physics did not take.
        std::optional<physics::BodyId> body;
        bool used_mesh = false;
        std::uint64_t disabled_parts = 0;
    };
    struct Square {
        /// What it was made from.
        KnownThings::Things things;
        std::vector<ThingId> hidden;
        std::map<ThingId, Solid> solid;
        bool is_complete = false;
    };

    void clear(Square& square);
    /// Takes away what is not there any more. What stays is never gone in between, as
    /// somebody may stand on it.
    void clean(Square& square);
    /// False when the frame has no time for more.
    [[nodiscard]] bool fill(const things::ThingSquare& key, Square& square);
    [[nodiscard]] std::optional<physics::BodyId> put(const land::CityPlace& city,
                                                     const things::Thing& thing, bool& used_mesh,
                                                     std::uint64_t disabled_parts);
    void remove(const Solid& solid);

    /// Elsewhere, as this lives on the small stack of the drawing thread.
    std::unique_ptr<physics::WorldState> world_;
    ThingsInTheWay in_the_way_;
    loose::PlacedShapes shapes_;
    const ThingAnimBook* anims_ = nullptr;
    std::map<things::ThingSquare, Square> squares_;
    std::vector<physics::BodyId> free_;
    std::uint32_t numbers_ = 0;
    std::uint64_t last_mesh_revision_ = 0;
    std::uint64_t last_mask_revision_ = 0;
    std::size_t left_ = 0;
    std::size_t hulls_before_ = 0;
    bool is_complete_ = true;
};

}  // namespace vw::client
