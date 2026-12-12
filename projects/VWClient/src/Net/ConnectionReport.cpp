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
        case ConnectionState::AppTooOld:
            return "Vision World has changed. Please update the app to come in.";
        case ConnectionState::ServerTooOld:
            return "Vision World is being updated. You will be let in soon.";
    }
    return {};
}

LinkHealth ConnectionReport::health() const {
    switch (state) {
        case ConnectionState::NoServer:
        case ConnectionState::Connected:
            return LinkHealth::Fine;
        case ConnectionState::Connecting:
            return LinkHealth::Waiting;
        default:
            return LinkHealth::Broken;
    }
}

}  // namespace vw::client
