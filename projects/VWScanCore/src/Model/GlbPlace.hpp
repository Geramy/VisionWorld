#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <flatbuffers/flexbuffers.h>

#include <array>

namespace vw::scan {

/// Where a part of a .glb file stands: turned, sized and moved.
class GlbPlace {
public:
    GlbPlace() = default;
    /// From "matrix", or from "translation", "rotation" and "scale".
    explicit GlbPlace(const flexbuffers::Map& node);

    /// A place inside this one.
    [[nodiscard]] GlbPlace operator*(const GlbPlace& inner) const;

    [[nodiscard]] avatar::Vector3 point(const std::array<float, 3>& from) const;
    /// Of length 1. Points up when the file gives no direction.
    [[nodiscard]] avatar::Vector3 direction(const std::array<float, 3>& from) const;
    /// A mirror turns every triangle inside out.
    [[nodiscard]] bool is_mirror() const;
    /// Unit rotation of the upper 3x3 basis (columns normalized).
    [[nodiscard]] avatar::Rotation rotation() const;

private:
    using Column = std::array<float, 3>;
    [[nodiscard]] Column across(int first, int second) const;

    std::array<Column, 4> columns_{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0, 0, 0}}};
};

}  // namespace vw::scan
