#include <VWNexusNet/App/Housekeeping.hpp>

#include <VWNexusNet/Net/PatientJoin.hpp>

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <exception>
#include <mutex>
#include <string>
#include <utility>

namespace vw::nexus {
namespace {

constexpr std::chrono::seconds kPause{5};

}  // namespace

Housekeeping::Housekeeping(NexusSession& session, Duty duty)
    : thread_([&session, duty = std::move(duty)](const std::stop_token& stop) {
          run(stop, session, duty);
      }) {}

void Housekeeping::run(const std::stop_token& stop, NexusSession& session, const Duty& duty) {
    std::mutex mutex;
    std::condition_variable_any stopped;
    std::string problem;
    while (!stop.stop_requested()) {
        static_cast<void>(PatientJoin::run(
            session, [&] { return stop.stop_requested(); },
            [](const std::string& reason) {
                std::printf("Out of the network: %s\n", reason.c_str());
                std::fflush(stdout);
            }));
        try {
            duty();
            problem.clear();
        } catch (const std::exception& error) {
            if (problem != error.what()) {
                problem = error.what();
                std::printf("%s\n", problem.c_str());
                std::fflush(stdout);
            }
        }
        std::unique_lock lock{mutex};
        stopped.wait_for(lock, stop, kPause, [] { return false; });
    }
}

}  // namespace vw::nexus
