#include <VWShared/Core/StopSignal.hpp>

#include <csignal>

namespace vw {
namespace {

volatile std::sig_atomic_t stop_received = 0;

extern "C" void remember_stop(int) {
    stop_received = 1;
}

}  // namespace

void StopSignal::listen() {
    std::signal(SIGINT, remember_stop);
    std::signal(SIGTERM, remember_stop);
}

bool StopSignal::received() {
    return stop_received != 0;
}

}  // namespace vw
