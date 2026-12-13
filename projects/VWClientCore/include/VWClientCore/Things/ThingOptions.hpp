#pragma once

#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Things/ThingDesk.hpp>

namespace vw::client {

/// What the player may do with a thing that they look at, and with ground to build on.
class ThingOptions {
public:
    /// `desk` must outlive the options.
    static void add(OptionList& options, ThingDesk& desk);
};

}  // namespace vw::client
