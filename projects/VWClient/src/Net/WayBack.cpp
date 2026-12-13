#include <VWClient/Net/WayBack.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Net/NetworkAway.hpp>
#include <VWClientCore/Net/StillClosed.hpp>
#include <VWClientCore/Net/WorldBusy.hpp>
#include <VWClientCore/Net/WorldClosed.hpp>

#include <stdexcept>

namespace vw::client {

WayBack::Next WayBack::after_problem(ConnectionState told) {
    try {
        throw;
    } catch (const StillClosed&) {
        const auto state = ++stuck_ < kOftenStuck ? ConnectionState::StillConnecting
                                                  : ConnectionState::NoNetwork;
        return {state, wait_.after_stuck()};
    } catch (const NetworkAway& error) {
        if (told != ConnectionState::NoNetwork) {
            StartupLog::write(error.what());
        }
        return {ConnectionState::NoNetwork, ReturnPause::after_no_network()};
    } catch (const WorldBusy& error) {
        StartupLog::write(error.what());
        return {ConnectionState::Busy, wait_.after_busy()};
    } catch (const WorldClosed& error) {
        StartupLog::write(error.what());
        return {ConnectionState::WorldClosed, wait_.after_failure()};
    } catch (const std::runtime_error& error) {
        StartupLog::write(error.what());
        return {ConnectionState::NoAnswer, wait_.after_failure()};
    }
}

std::chrono::milliseconds WayBack::after_visit(std::chrono::steady_clock::duration time,
                                               bool was_called_off) {
    stuck_ = 0;
    return was_called_off ? wait_.after_break() : wait_.after_visit(time);
}

}  // namespace vw::client
