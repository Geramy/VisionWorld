#pragma once

#include <VWPhysics/Registry/IPart.hpp>
#include <VWShared/Globe/PieceId.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// A square of cells in a piece of land: the corners from (column, row) on, kPoints along
/// each side, row after row.
struct GroundWindow {
    static constexpr std::uint32_t kCells = 32;
    static constexpr std::uint32_t kPoints = kCells + 1;
    static constexpr std::size_t kCorners = std::size_t{kPoints} * kPoints;

    globe::PieceId piece;
    std::uint32_t column = 0;
    std::uint32_t row = 0;

    [[nodiscard]] friend bool operator==(const GroundWindow&, const GroundWindow&) = default;
};

/// CRTP base of the land that things stand on. Derived provides:
///   static constexpr PartId kId;
///   bool do_heights(const GroundWindow& window, std::span<float> heights) const;
/// do_heights writes metres above the sea for the corners of the window and returns true, or
/// returns false where no land is known: things wait there. The engine asks once and keeps
/// the answer until PhysicsWorld::ground_changed(). It makes the same triangles of them that
/// the app draws.
template <typename Derived>
class IGround : public IPart<Derived> {
public:
    [[nodiscard]] bool heights(const GroundWindow& window,
                               std::span<float, GroundWindow::kCorners> out) const {
        return this->self().do_heights(window, out);
    }
};

template <typename T>
concept GroundPart = std::derived_from<T, IGround<T>> && requires {
    { T::id() } -> std::same_as<PartId>;
};

}  // namespace vw::physics
