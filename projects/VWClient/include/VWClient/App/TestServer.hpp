#pragma once

#include <string>

namespace vw::client {

/// The vw_trusting_server whose address a tester typed on the settings page. Only
/// development builds have it; in others all texts are empty.
class TestServer {
public:
    /// As they typed it. Empty when it is no address that a test server may have.
    [[nodiscard]] static std::string address();

    /// Who the player is there. Empty before they entered with a name.
    [[nodiscard]] static std::string person();
};

}  // namespace vw::client
