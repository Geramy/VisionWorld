#pragma once

#include <VWShared/Land/LandRequest.hpp>
#include <VWShared/Land/Refusal.hpp>

#include <optional>
#include <string>

namespace vw::client {

/// One sentence for the player about what they asked for, in English. The refusal is empty
/// when it is done.
[[nodiscard]] std::string what_became_of(const land::LandRequest& request,
                                         const std::optional<land::Refusal>& refusal);

}  // namespace vw::client
