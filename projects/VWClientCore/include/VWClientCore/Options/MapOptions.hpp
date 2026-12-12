#pragma once

#include <VWClientCore/Options/OptionList.hpp>

#include <functional>
#include <optional>

namespace vw::client {

/// What can be done with a place on one of the maps, besides going there.
class MapOptions {
public:
    struct Actions {
        std::function<void()> open_large_map;
        /// Empty takes the mark away.
        std::function<void(const std::optional<wire::WorldPosition>&)> set_mark;
    };

    static void add(OptionList& options, const Actions& actions);
};

}  // namespace vw::client
