#pragma once

#include <VWPhysics/Registry/IGround.hpp>
#include <VWServer/Land/LandStore.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::server {

/// The land the loose physics world stands on. A window asks for the heights of the piece it
/// lies in, read from that piece's chunk. Where the piece has not been worked out yet the
/// answer is "unknown", and things wait there until the land arrives.
class ServerLand : public physics::IGround<ServerLand> {
public:
    static constexpr physics::PartId kId{40};

    /// `land` must outlive this.
    explicit ServerLand(LandStore* land = nullptr) : land_(land) {}

private:
    friend class physics::IGround<ServerLand>;

    [[nodiscard]] bool do_heights(const physics::GroundWindow& window,
                                  std::span<float> heights) const {
        if (land_ == nullptr || !land_->is_ready(window.piece)) {
            return false;
        }
        const auto& chunk = *land_->get(window.piece).chunk();
        for (std::uint32_t row = 0; row < physics::GroundWindow::kPoints; ++row) {
            for (std::uint32_t column = 0; column < physics::GroundWindow::kPoints; ++column) {
                heights[std::size_t{row} * physics::GroundWindow::kPoints + column] =
                    chunk.sample(window.column + column, window.row + row);
            }
        }
        return true;
    }

    LandStore* land_;
};

}  // namespace vw::server
