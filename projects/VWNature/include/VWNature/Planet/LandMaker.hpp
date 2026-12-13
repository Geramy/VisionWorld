#pragma once

#include <VWNature/Land/Need.hpp>
#include <VWNature/Planet/PlanFile.hpp>
#include <VWNature/Planet/PlanetGround.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace vw::nature {

/// Makes the land that nobody has changed yet, in pieces as they travel and by the place. The
/// same planet always gives the same land. Copies share what was worked out. A piece takes
/// longer than a step of the world, so threads of their own make them.
class LandMaker {
public:
    static constexpr std::uint32_t kFirstVersion = 1;
    /// Grows whenever the same plan would give other land. Land that someone owns must stay as
    /// it was, so its old shape has to be stored before this changes.
    static constexpr std::uint16_t kShape = PlanFile::kRecipe;

    /// How high the ground is everywhere on a ball without a plan.
    static constexpr float kLevelMetres = 5.0F;

    /// Without `ground` the planet is a smooth ball with no water, for tests.
    explicit LandMaker(std::shared_ptr<const PlanetGround> ground = nullptr);

    /// The finest land. Waits a second or more when it was not worked out yet.
    [[nodiscard]] TerrainChunk chunk(const globe::PieceId& piece) const;
    /// The same land seen from far above.
    [[nodiscard]] OverviewTile tile(const globe::PieceId& piece) const;

    /// The height that the finest land has at a place. Waits like chunk().
    [[nodiscard]] float ground_at(const wire::WorldPosition& place) const;
    /// The same, but empty instead of waiting. Has the land worked out then.
    [[nodiscard]] std::optional<float> known_ground_at(const wire::WorldPosition& place) const;
    /// The level of a river or lake there. Empty where there is none but the sea, and where the
    /// land was not worked out yet.
    [[nodiscard]] std::optional<float> known_water_at(const wire::WorldPosition& place) const;

    /// True when none of the above has to wait. Otherwise has the land worked out, so ask
    /// again later. Never waits itself.
    [[nodiscard]] bool is_ready(const globe::PieceId& piece, Need need = Need::Now) const;
    /// Has all land worked out that someone there could soon come to.
    void prepare_around(const wire::WorldPosition& place) const;
    /// Waits until the land there is worked out.
    void wait_for(const wire::WorldPosition& place) const { static_cast<void>(ground_at(place)); }
    /// Waits until all that anyone asked for is worked out. For tests whose clock is faster
    /// than the world.
    void finish() const;

private:
    struct Workshop;

    [[nodiscard]] static TerrainChunk make_chunk(const PlanetGround& ground, const globe::PieceId& piece);
    [[nodiscard]] static OverviewTile make_tile(const PlanetGround& ground, const globe::PieceId& piece);

    std::shared_ptr<const PlanetGround> ground_;
    /// Null without `ground_`.
    std::shared_ptr<Workshop> workshop_;
};

}  // namespace vw::nature
