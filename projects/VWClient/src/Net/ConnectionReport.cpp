#include <VWClient/Net/ConnectionReport.hpp>

#include <algorithm>
#include <chrono>

namespace vw::client {

ConnectionReport ConnectionReport::suspended(const land::Term& term) {
    ConnectionReport report{.state = ConnectionState::Suspended};
    if (term.until) {
        const auto left = std::chrono::ceil<std::chrono::days>(*term.until -
                                                               std::chrono::system_clock::now());
        report.days_away = static_cast<std::uint16_t>(std::clamp<std::int64_t>(left.count(), 1, 65'535));
    }
    return report;
}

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
        case ConnectionState::StillConnecting:
            return "Still connecting, trying again.";
        case ConnectionState::NoNetwork:
            return "The world cannot be reached. Is there internet here?";
        case ConnectionState::WorldClosed:
            return "The world is closed at the moment. You will be let in as soon as it opens.";
        case ConnectionState::NoAnswer:
            return "Can't reach the world. Trying again.";
        case ConnectionState::Busy:
            return "Many people are arriving. You will be let in soon.";
        case ConnectionState::Lost:
            return "The connection was lost. Connecting again.";
        case ConnectionState::AppTooOld:
            return "The world has changed. Please update the app to come in.";
        case ConnectionState::ServerTooOld:
            return "The world is being updated. You will be let in soon.";
        case ConnectionState::Suspended:
            if (days_away == 0) {
                return "You are suspended and cannot come in any more.";
            }
            return days_away == 1 ? "You are suspended. You can come back in a day."
                                  : "You are suspended. You can come back in " +
                                        std::to_string(days_away) + " days.";
        case ConnectionState::OtherDevice:
            return "You went on with another device. To come back here, leave and enter again.";
        case ConnectionState::Removed:
            return "Everything about you was removed.";
    }
    return {};
}

LinkHealth ConnectionReport::health() const {
    switch (state) {
        case ConnectionState::NoServer:
        case ConnectionState::Connected:
            return LinkHealth::Fine;
        case ConnectionState::Connecting:
        case ConnectionState::StillConnecting:
            return LinkHealth::Waiting;
        default:
            return LinkHealth::Broken;
    }
}

}  // namespace vw::client
