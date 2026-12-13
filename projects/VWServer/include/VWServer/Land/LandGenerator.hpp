#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWServer/Nature/AreaLibrary.hpp>
#include <VWServer/Nature/LandSquare.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace vw::server {

/// Makes the land nobody has changed yet: continents and islands with mountains and
/// rivers, and a flat hill to start on. The same seed always gives the same land. Copies
/// share what was worked out.
class LandGenerator {
public:
    static constexpr std::uint32_t kFirstVersion = 1;

    /// Grows whenever the same seed would give other land. Land that someone owns must
    /// stay as it was, so its old shape has to be stored before this changes.
    static constexpr std::uint16_t kShape = 1;

    using Need = AreaLibrary::Need;

    /// `start` is the middle of the hill, where the land has height 0.
    LandGenerator(std::uint64_t seed, const wire::WorldPosition& start);

    /// Waits a second or more when the area around it was not worked out yet.
    [[nodiscard]] TerrainChunk generate(const TerrainChunkId& id) const;
    /// The same land seen from far above.
    [[nodiscard]] OverviewTile generate(const OverviewTileId& id) const;

    /// The height that generate(id) has at (x, z), without making it all.
    [[nodiscard]] float ground_at(const TerrainChunkId& id, float x, float z) const;
    /// The same, but empty instead of waiting. Has the area worked out then.
    [[nodiscard]] std::optional<float> known_ground_at(const TerrainChunkId& id, float x,
                                                       float z) const;

    /// The level of a river or lake in metres there, as in generate(id). Empty where there
    /// is none but the sea, and where the area was not worked out yet.
    [[nodiscard]] std::optional<float> known_water_at(const TerrainChunkId& id, float x,
                                                      float z) const;

    /// True when none of the above has to wait. Otherwise has the area worked out, so ask
    /// again later. Never waits itself.
    [[nodiscard]] bool is_ready(const TerrainChunkId& id, Need need = Need::Now) const;
    [[nodiscard]] bool is_ready(const OverviewTileId& id, Need need = Need::Later) const;

    /// Has all land around a place worked out that someone there could soon walk to.
    void prepare_around(const wire::WorldPosition& place) const;

    /// Waits until the area around a place is worked out.
    void wait_for(const wire::WorldPosition& place) const;

    /// Waits until all that anyone asked for is worked out. For tests whose clock is
    /// faster than the world.
    void finish() const { library_->finish(); }

private:
    struct Place {
        double x = 0.0;
        double z = 0.0;
    };
    struct Square {
        double x = 0.0;
        double z = 0.0;
        double metres_apart = 1.0;
    };

    [[nodiscard]] Place from_start(const wire::WorldPosition& position) const;
    [[nodiscard]] Square square_at(const wire::WorldPosition& corner, double metres_apart) const;
    [[nodiscard]] bool is_ready(const Square& square, Need need) const;
    /// As TerrainChunk and OverviewTile keep them.
    struct Samples {
        std::vector<std::int32_t> heights;
        std::shared_ptr<const WaterSheet> water;
    };

    /// `steps_per_metre` is how finely heights are kept.
    [[nodiscard]] Samples sample(const Square& square, double steps_per_metre) const;
    /// Null when there is none but the sea.
    [[nodiscard]] static std::shared_ptr<const WaterSheet> sample_water(LandSquare& land,
                                                                        const Square& square,
                                                                        double steps_per_metre);

    std::shared_ptr<AreaLibrary> library_;
    double start_x_;
    double start_z_;
};

}  // namespace vw::server
