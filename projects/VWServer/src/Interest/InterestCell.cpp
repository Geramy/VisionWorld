#include <VWServer/Interest/InterestCell.hpp>

#include <VWShared/Core/WorldPosition.hpp>

namespace vw::server {
namespace {

constexpr auto kCellsPerSector =
    static_cast<std::int64_t>(kSectorSizeMetres / InterestCell::kSizeMetres);
static_assert(static_cast<float>(kCellsPerSector) * InterestCell::kSizeMetres == kSectorSizeMetres);

std::int64_t cell_along_axis(std::int32_t sector, float local) {
    return sector * kCellsPerSector + static_cast<std::int64_t>(local / InterestCell::kSizeMetres);
}

}  // namespace

InterestCell InterestCell::containing(const wire::WorldPosition& position) {
    return {.z = cell_along_axis(position.sector_z(), position.local().z()),
            .x = cell_along_axis(position.sector_x(), position.local().x())};
}

}  // namespace vw::server
