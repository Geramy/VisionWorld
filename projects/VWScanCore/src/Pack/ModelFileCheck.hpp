#pragma once

#include <VWScanCore/Pack/ModelFile.hpp>

namespace vw::scan {

/// Whether every number in a file of a stranger can be trusted by what draws it.
struct ModelFileCheck {
    [[nodiscard]] static bool is_good(const wire::ModelFile& file, const ModelFile::Limits& limits);
};

}  // namespace vw::scan
