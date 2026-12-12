#pragma once

#include <VWNexusNet/Net/NexusSession.hpp>

#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

namespace vw::nexus {

/// Keeps a server in the network, and does its other small duties now and then, on a
/// thread of its own, as both may take seconds.
class Housekeeping {
public:
    /// May throw std::runtime_error. It is tried again after a pause.
    using Duty = std::function<void()>;

    /// `session` must outlive this, and nobody else may use it meanwhile.
    explicit Housekeeping(NexusSession& session, Duty duty = [] {});

    /// Does its duties within a second and not after the whole pause.
    void hurry();

private:
    void run(const std::stop_token& stop, NexusSession& session, const Duty& duty);

    std::mutex mutex_;
    std::condition_variable_any is_wanted_;
    bool has_to_hurry_ = false;
    std::jthread thread_;
};

}  // namespace vw::nexus
