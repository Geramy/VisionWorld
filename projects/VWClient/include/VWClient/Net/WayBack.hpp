#pragma once

#include <VWClient/Net/ConnectionReport.hpp>
#include <VWClientCore/Net/ReturnPause.hpp>

#include <chrono>

namespace vw::client {

/// What the player hears after a way in that did not work, and when the next one begins.
class WayBack {
public:
    struct Next {
        ConnectionState state;
        std::chrono::milliseconds pause;
    };

    /// Only while a std::runtime_error is being handled, about which it decides. Anything else
    /// goes on. Writes the reason down unless the player was told the same as `told` before.
    [[nodiscard]] Next after_problem(ConnectionState told);
    [[nodiscard]] std::chrono::milliseconds after_visit(std::chrono::steady_clock::duration time,
                                                        bool was_called_off);

private:
    /// In a row. Then it is hardly the app any more.
    static constexpr int kOftenStuck = 3;

    ReturnPause wait_;
    int stuck_ = 0;
};

}  // namespace vw::client
