#include <VWNexusNet/Net/PatientJoin.hpp>

#include <VWClientCore/Net/Backoff.hpp>

#include <stdexcept>
#include <thread>

namespace vw::nexus {

NexusClient PatientJoin::run(NexusSession& session, const std::function<bool()>& should_stop,
                             const std::function<void(const std::string& reason)>& on_failure) {
    using Clock = std::chrono::steady_clock;
    constexpr std::chrono::milliseconds kNap{100};

    for (client::Backoff backoff; !should_stop();) {
        try {
            return session.join();
        } catch (const std::runtime_error& error) {
            on_failure(error.what());
        }
        for (const auto next = Clock::now() + backoff.next();
             Clock::now() < next && !should_stop();) {
            std::this_thread::sleep_for(kNap);
        }
    }
    return nullptr;
}

}  // namespace vw::nexus
