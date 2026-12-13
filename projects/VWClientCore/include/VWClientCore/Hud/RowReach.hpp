#pragma once

#include <VWClientCore/Hud/RowPlane.hpp>

#include <optional>

namespace vw::client {

/// Says how far from the eyes a row can hang that must stay inside a box. The system shows its
/// own views only in such a box, which stands still in the room while the player turns.
class RowReach {
public:
    /// `eye` and `row` are measured from the middle of the box, along its sides. Empty when the
    /// row would end outside, or hang too near to look at.
    [[nodiscard]] std::optional<float> metres(const avatar::Vector3& eye, const RowPlane& row,
                                              const avatar::Vector3& half_size);

private:
    bool fits_ = false;
};

}  // namespace vw::client
