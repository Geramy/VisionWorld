#pragma once

#include <VWShared/Land/LandAccess.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace vw::client {

/// Who may come to a piece of land, beside its owner and those with a right of their own.
enum class Visitors : std::uint8_t { Everyone, Friends, Nobody };

[[nodiscard]] Visitors visitors_of(const land::LandAccess& access);

/// What to ask for so that it becomes `wanted`. Whoever may no longer come loses the other
/// rights of visitors too, as some of them work from beyond the border.
[[nodiscard]] std::vector<land::GiveRight> requests_for(const land::LandAccess& access,
                                                        Visitors wanted);

/// What is true afterwards, in English.
[[nodiscard]] std::string_view in_words(Visitors visitors);

/// How it will be once the server agrees. `name` is for someone who had no right before.
[[nodiscard]] land::LandAccess after(const land::GiveRight& change, land::LandAccess access,
                                     std::string name);

}  // namespace vw::client
