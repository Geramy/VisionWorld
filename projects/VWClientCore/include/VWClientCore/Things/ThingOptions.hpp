#pragma once

#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Things/ThingDesk.hpp>

#include <functional>

namespace vw::client {

/// What the player may do with a thing that they look at, and with ground to build on.
class ThingOptions {
public:
    /// `desk` must outlive the options. `open_script` opens the Luau IDE; `open_edit` opens the
    /// full Object Edit Mode inspector (stats, physics settings, and object inventory/scripts).
    static void add(OptionList& options, ThingDesk& desk,
                    std::function<void(ThingId)> open_script = {},
                    std::function<void(ThingId)> open_edit = {});
};

}  // namespace vw::client
