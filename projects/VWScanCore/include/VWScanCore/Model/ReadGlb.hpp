#pragma once

#include <VWScanCore/Model/ModelLevel.hpp>

#include <VWShared/Core/Bytes.hpp>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace vw::scan {

struct GlbLimits {
    std::size_t file_bytes = 32U << 20U;
    /// All levels together.
    std::size_t triangles = 100'000;
    std::size_t levels = 4;
    std::uint32_t picture_side = 4096;
    float longest_side_metres = 100.0F;
};

enum class GlbTrouble : std::uint8_t {
    kNone,
    kNotGlb,
    kDamaged,
    kFileTooLarge,
    kTooManyTriangles,
    kTooManyLevels,
    kPictureTooLarge,
    kTooWide,
    kNothingInside,
    /// Points to files or addresses outside, which are never opened.
    kNeedsOtherFiles,
    kManyMaterials,
    kNotSupported,
};

struct GlbReading {
    /// Empty when there is trouble.
    std::vector<ModelLevel> levels;
    GlbTrouble trouble = GlbTrouble::kNone;
};

/// Reads a .glb file that a stranger may have made. Meshes whose names end in _LOD1, _LOD2 and so
/// on are the coarser levels, all others together are the first. Pictures are measured, not
/// unpacked.
[[nodiscard]] GlbReading read_glb(ByteView file, const GlbLimits& limits = {});

/// For the person who brought the file.
[[nodiscard]] std::string_view words_for(GlbTrouble trouble);

}  // namespace vw::scan
