#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWLoose/Things/PlacedShapes.hpp>
#include <VWPhysics/World/WorldState.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <array>
#include <functional>
#include <memory>

namespace vw::server {

/// Whether somebody can have gone somewhere without passing through what people built. The
/// device already stops them, so this is for an app that somebody changed. Whoever is refused
/// is put back after a second, and the view with them, so it never refuses what may be true.
class ThingWalls {
public:
    enum class Way {
        Free,
        /// They end inside something: in their room nothing holds them back. From there they
        /// may only go back out on the side where they came in.
        Inside,
        Through,
    };
    struct Step {
        /// Where the feet were when they last stood in nothing, and where they say they are.
        wire::WorldPosition from;
        wire::WorldPosition to;
        float scale = 1.0F;
        /// Since they were last heard. They may have walked around something meanwhile.
        float seconds = 0.0F;
    };
    /// Who may change a thing may pass it, as it lets them through while they move it.
    using MayPass = std::function<bool(const land::PlacedThing&)>;
    /// Optional lookup returning a bitmask of 1-based non-solid mesh part IDs (e.g., an open door).
    using PartMaskFn = std::function<std::uint64_t(ThingId)>;

    ThingWalls();

    /// Supplies decoded `.vwmodel` triangle meshes so imported models validate by actual mesh BVH.
    void set_meshes(std::shared_ptr<loose::ModelMeshBank> bank) { meshes_ = std::move(bank); }
    void set_part_masks(PartMaskFn fn) { part_masks_ = std::move(fn); }

    /// Whether the player may go there. Keeps where they come from.
    [[nodiscard]] bool let_on(PlayerSession& who, const wire::Move& move, TimePoint now,
                              const land::LandBooks& books, const MayPass& may_pass) const;

    [[nodiscard]] Way look_at(const land::LandBooks& books, const Step& step,
                              const MayPass& may_pass) const;

private:
    struct Form {
        physics::Shape shape;
        physics::Real3 middle;
        physics::Turn turn;
    };
    class Near;

    [[nodiscard]] Way look_in(const land::ThingBook& book, AreaId city,
                              const avatar::Vector3& from, const avatar::Vector3& to,
                              const Step& step, const MayPass& may_pass) const;
    [[nodiscard]] Way look_around(const land::ThingBook& book, AreaId city,
                                  const avatar::Vector3& from, const avatar::Vector3& to,
                                  const Step& step, const MayPass& may_pass) const;

    /// Only for its hulls.
    std::unique_ptr<physics::WorldState> world_;
    /// Each shape with sides of 1 m, in the order of things::Shape.
    std::array<Form, 5> forms_;
    std::shared_ptr<loose::ModelMeshBank> meshes_;
    PartMaskFn part_masks_;
};

}  // namespace vw::server
