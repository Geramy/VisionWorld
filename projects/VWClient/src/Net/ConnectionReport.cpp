#include <VWClient/Net/ConnectionReport.hpp>

namespace vw::client {

std::string ConnectionReport::in_words() const {
    switch (state) {
        case ConnectionState::NoServer:
            return "You are exploring on your own.";
        case ConnectionState::BadAddress:
            return "That server address does not look right.";
        case ConnectionState::Connecting:
            return "Looking for the server.";
        case ConnectionState::Connected:
            if (others_in_view == 0) {
                return "Connected. Nobody else is nearby.";
            }
            return others_in_view == 1
                       ? "Connected. One other person is nearby."
                       : "Connected. " + std::to_string(others_in_view) +
                             " other people are nearby.";
        case ConnectionState::NoAnswer:
            return "The server does not answer. Trying again.";
        case ConnectionState::Lost:
            return "The connection was lost. Trying again.";
    }
    return {};
}

}  // namespace vw::client
