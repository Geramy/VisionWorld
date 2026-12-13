#pragma once

#include <VWScanCore/Model/IModelReader.hpp>

namespace vw::scan {

/// .glb files. Meshes whose names end in _LOD1, _LOD2 and so on are the coarser levels, all
/// others together are the first. Pictures are measured, not unpacked.
class GlbReader : public IModelReader<GlbReader> {
private:
    friend IModelReader<GlbReader>;
    [[nodiscard]] static bool do_knows(ByteView file, std::string_view ending);
    [[nodiscard]] static Model do_read(ByteView file, const ModelLimits& limits);
};

}  // namespace vw::scan
