#pragma once

#include <VWScanCore/Model/ModelReading.hpp>

namespace vw::scan {

/// Looks again at what a reader made, so that a mistake in one reader cannot hurt anyone who
/// uses the model.
class ModelCheck {
public:
    [[nodiscard]] static ModelTrouble trouble_with(const Model& model, const ModelLimits& limits);
};

}  // namespace vw::scan
