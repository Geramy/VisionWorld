#pragma once

#include <VWShared/Land/Refusal.hpp>

#include <string_view>

namespace vw::client {

/// One sentence that tells a player why something with land or a group did not work.
[[nodiscard]] std::string_view in_words(land::Refusal refusal);

}  // namespace vw::client
