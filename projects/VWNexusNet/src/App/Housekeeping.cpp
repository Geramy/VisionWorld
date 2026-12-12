#include <VWNexusNet/App/Housekeeping.hpp>

#include <VWNexusNet/Net/PatientJoin.hpp>

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>

namespace vw::nexus {
namespace {

constexpr std::chrono::seconds kPause{5};

}  // namespace

Housekeeping::Housekeeping(NexusSession& session, GroupDesk& desk)
    : thread_([&session, &desk](const std::stop_token& stop) { run(stop, session, desk); }) {}

void Housekeeping::run(const std::stop_token& stop, NexusSession& session, GroupDesk& desk) {
    std::mutex mutex;
    std::condition_variable_any stopped;
    while (!stop.stop_requested()) {
        static_cast<void>(PatientJoin::run(
            session, [&] { return stop.stop_requested(); },
            [](const std::string& reason) {
                std::printf("Out of the network: %s\n", reason.c_str());
                std::fflush(stdout);
            }));
        for (const auto& banned : desk.apply_bans()) {
            std::printf("Banned: %s\n", banned.fingerprint().c_str());
            std::fflush(stdout);
        }
        std::unique_lock lock{mutex};
        stopped.wait_for(lock, stop, kPause, [] { return false; });
    }
}

}  // namespace vw::nexus
