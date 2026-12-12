#pragma once

#import <VWClient/App/OptionPage.h>

#include <VWClientCore/Options/OptionPage.hpp>

namespace vw::client {

[[nodiscard]] VWOptionPage* make_option_page(const OptionPage& page);

}  // namespace vw::client
