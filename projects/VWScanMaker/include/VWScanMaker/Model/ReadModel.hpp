#pragma once

#import <Foundation/Foundation.h>

#include <VWScanCore/Model/ModelLevel.hpp>

#include <optional>

namespace vw::scan {

/// What Object Capture wrote as .usdz, as one mesh with its color and normal pictures.
[[nodiscard]] std::optional<ModelLevel> read_model(NSURL* file);

}  // namespace vw::scan
