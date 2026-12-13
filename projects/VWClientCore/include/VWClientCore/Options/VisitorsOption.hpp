#pragma once

#include <VWClientCore/Options/Option.hpp>
#include <VWClientCore/Ownership/RightsLink.hpp>

#include <functional>
#include <memory>

namespace vw::client {

/// To open land to everyone or to fewer people, or to choose them one by one on a page.
class VisitorsOption {
public:
    /// `open_page` shows the page about who may do what on the land that `rights` looks at.
    [[nodiscard]] static Option make(std::shared_ptr<RightsLink> rights,
                                     std::function<void()> open_page);
};

}  // namespace vw::client
