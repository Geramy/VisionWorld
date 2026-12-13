#include <VWShared/Core/WorldPosition.hpp>

#include <cstdint>

namespace vw {
namespace {

float axis_offset(std::int32_t from_sector, float from, std::int32_t to_sector, float to) {
    const auto sectors = static_cast<double>(to_sector) - static_cast<double>(from_sector);
    return static_cast<float>(sectors * kSectorSizeMetres + (static_cast<double>(to) - from));
}

struct AxisPosition {
    std::int32_t sector;
    float local;
};

AxisPosition move_along_axis(std::int32_t sector, float local, float offset) {
    const double moved = static_cast<double>(local) + offset;
    const double sectors = std::floor(moved / kSectorSizeMetres);
    const auto inside = static_cast<float>(moved - sectors * kSectorSizeMetres);
    // A tiny negative offset can round up to exactly one sector.
    const bool rounded_up = inside >= kSectorSizeMetres;
    // Beyond the last sector comes the first one again.
    const auto next = std::int64_t{sector} + static_cast<std::int64_t>(sectors) + (rounded_up ? 1 : 0);
    return {static_cast<std::int32_t>(next), rounded_up ? 0.0F : inside};
}

}  // namespace

wire::Vec3 offset_between(const wire::WorldPosition& from, const wire::WorldPosition& to) {
    return {axis_offset(from.sector_x(), from.local().x(), to.sector_x(), to.local().x()),
            to.local().y() - from.local().y(),
            axis_offset(from.sector_z(), from.local().z(), to.sector_z(), to.local().z())};
}

wire::WorldPosition moved_by(const wire::WorldPosition& position, const wire::Vec3& offset) {
    const auto x = move_along_axis(position.sector_x(), position.local().x(), offset.x());
    const auto z = move_along_axis(position.sector_z(), position.local().z(), offset.z());
    return {x.sector, z.sector, wire::Vec3{x.local, position.local().y() + offset.y(), z.local}};
}

float height_of(const wire::WorldPosition& position) {
    return position.local().y();
}

wire::WorldPosition at_height(const wire::WorldPosition& position, float metres) {
    const auto& local = position.local();
    return {position.sector_x(), position.sector_z(), wire::Vec3{local.x(), metres, local.z()}};
}

float length(const wire::Vec3& v) {
    return std::hypot(v.x(), v.y(), v.z());
}

}  // namespace vw
