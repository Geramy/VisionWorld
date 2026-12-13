#pragma once

#include <VWScanCore/Model/ModelLevel.hpp>

#include <VWShared/Core/Bytes.hpp>

#include <optional>
#include <span>

namespace vw::scan {

/// A .glb file with the meshes Thing, Thing_LOD1, Thing_LOD2 and so on, named as the levels of
/// the avatars are. Nothing when a level is empty or does not fit together.
[[nodiscard]] std::optional<ByteBuffer> write_glb(std::span<const ModelLevel> levels);

}  // namespace vw::scan
