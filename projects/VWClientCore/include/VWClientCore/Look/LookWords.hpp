#pragma once

#include <VWShared/Avatar/Skeleton.hpp>

namespace vw::client {

/// What players read about parts of their look.
struct LookWords {
    static const char* title(avatar::LookSlot slot);
};

}  // namespace vw::client
