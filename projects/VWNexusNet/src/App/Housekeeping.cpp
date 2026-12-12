#include <VWNexusNet/App/Housekeeping.hpp>

#include <VWNexusNet/Net/PatientJoin.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <string>
#include <utility>

namespace vw::nexus {
namespace {

constexpr std::chrono::seconds kPause{5};
/// Between the starts of two rounds. Anybody can make a reason to hurry, and the network
/// must not get too many requests from this identity.
constexpr std::chrono::seconds kLeastPause{1};

}  // namespace

Housekeeping::Housekeeping(NexusSession& session, Duty duty)
    : thread_([this, &session, duty = std::move(duty)](const std::stop_token& stop) {
          run(stop, session, duty);
      }) {}

void Housekeeping::hurry() {
    {
        const std::scoped_lock lock{mutex_};
        has_to_hurry_ = true;
    }
    is_wanted_.notify_one();
}

void Housekeeping::run(const std::stop_token& stop, NexusSession& session, const Duty& duty) {
    std::string problem;
    while (!stop.stop_requested()) {
        const auto started = std::chrono::steady_clock::now();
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
        std::unique_lock lock{mutex_};
        is_wanted_.wait_for(lock, stop, kPause, [this] { return has_to_hurry_; });
        is_wanted_.wait_until(lock, stop, started + kLeastPause, [] { return false; });
        has_to_hurry_ = false;
    }
}

}  // namespace vw::nexus
