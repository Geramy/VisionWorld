#pragma once

#include <VWPhysics/Registry/IGround.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::client {

/// The land the loose physics world on a device stands on. A window asks for the heights of
/// the piece it lies in, read from that piece's chunk. Where the piece has not arrived the
/// answer is "unknown", and things wait there until the land does.
class DeviceLand : public physics::IGround<DeviceLand> {
public:
    static constexpr physics::PartId kId{50};

    /// `land` must outlive this.
    explicit DeviceLand(const TerrainMap* land = nullptr) : land_(land) {}
    /// Reads the current land pointer from `source`, which must outlive this.
    explicit DeviceLand(const TerrainMap* const* source) : source_(source) {}

    /// Puts another land in its place, as when the land arrives or the visit ends.
    void set_land(const TerrainMap* land) { land_ = land; }

private:
    friend class physics::IGround<DeviceLand>;

    [[nodiscard]] bool do_heights(const physics::GroundWindow& window,
                                  std::span<float> heights) const {
        const auto* current = source_ != nullptr ? *source_ : land_;
        if (current == nullptr) {
            return false;
        }
        const auto chunk = current->find(window.piece);
        if (!chunk) {
            return false;
        }
        for (std::uint32_t row = 0; row < physics::GroundWindow::kPoints; ++row) {
            for (std::uint32_t column = 0; column < physics::GroundWindow::kPoints; ++column) {
                heights[std::size_t{row} * physics::GroundWindow::kPoints + column] =
                    chunk->sample(window.column + column, window.row + row);
            }
        }
        return true;
    }

    const TerrainMap* land_ = nullptr;
    const TerrainMap* const* source_ = nullptr;
};

}  // namespace vw::client
