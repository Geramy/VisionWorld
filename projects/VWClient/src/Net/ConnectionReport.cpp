#include <VWClient/Net/ConnectionReport.hpp>

namespace vw::client {

std::string ConnectionReport::in_words() const {
    switch (state) {
        case ConnectionState::NoServer:
            return "You are exploring on your own.";
        case ConnectionState::BadAddress:
            return "This copy of the app does not know where its server is.";
        case ConnectionState::Connecting:
            return "Connecting to the others.";
        case ConnectionState::Connected:
            if (others_in_view == 0) {
                return "Connected. Nobody else is nearby.";
            }
            return others_in_view == 1
                       ? "Connected. One other person is nearby."
                       : "Connected. " + std::to_string(others_in_view) +
                             " other people are nearby.";
        case ConnectionState::NoAnswer:
            return "Can't reach Vision World. Trying again.";
        case ConnectionState::Busy:
            return "Many people are arriving. You will be let in soon.";
        case ConnectionState::Lost:
            return "The connection was lost. Connecting again.";
    }
    return {};
}

}  // namespace vw::client
