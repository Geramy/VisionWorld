#pragma once

#include <VWScanCore/Model/Model.hpp>

namespace vw::scan {

/// The same model with `metres` for each unit. One that `is_tipped` has z up and is stood
/// upright.
[[nodiscard]] Model standing(Model model, float metres, bool is_tipped);

}  // namespace vw::scan
