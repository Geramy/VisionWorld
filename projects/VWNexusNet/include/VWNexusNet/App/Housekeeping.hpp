#pragma once

#include <VWNexusNet/Net/NexusSession.hpp>

#include <functional>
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

private:
    static void run(const std::stop_token& stop, NexusSession& session, const Duty& duty);

    std::jthread thread_;
};

}  // namespace vw::nexus
