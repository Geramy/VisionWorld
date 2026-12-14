#pragma once

#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Things/ThingDesk.hpp>

#include <functional>

namespace vw::client {

/// What the player may do with a thing that they look at, and with ground to build on.
class ThingOptions {
public:
    /// `desk` must outlive the options. `open_script`, when set, opens the in-world Luau IDE.
    static void add(OptionList& options, ThingDesk& desk,
                    std::function<void(ThingId)> open_script = {});
};

}  // namespace vw::client
