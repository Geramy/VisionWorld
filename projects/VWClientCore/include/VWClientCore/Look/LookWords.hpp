#pragma once

#include <VWClientCore/Look/LookReach.hpp>
#include <VWShared/Avatar/Skeleton.hpp>

namespace vw::client {

/// What players read about parts of their look.
struct LookWords {
    static const char* title(avatar::LookSlot slot);
    static const char* reach(LookReach reach);
};

}  // namespace vw::client
