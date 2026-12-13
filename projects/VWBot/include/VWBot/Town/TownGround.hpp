#pragma once

#include <VWBot/Town/Finish.hpp>
#include <VWBot/Town/TownPiece.hpp>

#include <functional>
#include <vector>

namespace vw::bot {

/// What one stands on in the town: the land, and the paving that lies on it. Everything
/// between two corners of the city, in metres along its x and z.
class TownGround {
public:
    /// How high the land is, from the level of the sea, in the frame of the city.
    using Land = std::function<float(float x, float z)>;

    struct Field {
        float low_x = 0.0F;
        float low_z = 0.0F;
        float high_x = 0.0F;
        float high_z = 0.0F;

        [[nodiscard]] static Field around(float x, float z, float wide, float deep) {
            return {x - wide / 2.0F, z - deep / 2.0F, x + wide / 2.0F, z + deep / 2.0F};
        }
        [[nodiscard]] bool holds(float x, float z) const {
            return x >= low_x && x <= high_x && z >= low_z && z <= high_z;
        }
    };

    explicit TownGround(Land land) : land_(std::move(land)) {}

    /// Covers a field with one even slab of stone that follows the land as well as it can and is
    /// nowhere below it. Its edges show no gap.
    void pave(TownPieces& pieces, const Field& field, const Finish& finish = Finish::kPaving);
    /// The same with slabs side by side that share one slope: so many along x and along z.
    void pave(TownPieces& pieces, const Field& field, int across, int down, const Finish& finish);

    /// On the paving where there is some, and else on the land.
    [[nodiscard]] float at(float x, float z) const;
    [[nodiscard]] float lowest(const Field& field) const;
    [[nodiscard]] float highest(const Field& field) const;

private:
    struct Slab {
        Field field;
        /// In the middle of the field, and how much it rises with each metre.
        float height = 0.0F;
        float along_x = 0.0F;
        float along_z = 0.0F;

        [[nodiscard]] float at(float x, float z) const {
            return height + along_x * (x - (field.low_x + field.high_x) / 2.0F) +
                   along_z * (z - (field.low_z + field.high_z) / 2.0F);
        }
    };

    template <typename Visit>
    void visit(const Field& field, const Visit& visit) const;
    [[nodiscard]] Slab fitted(const Field& field) const;

    Land land_;
    std::vector<Slab> slabs_;
};

}  // namespace vw::bot
