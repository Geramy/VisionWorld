#include <VWPairing/Finding/DnsTask.hpp>

#include <poll.h>

#include <utility>

namespace vw::pairing {

void DnsTask::stop() {
    if (task_ != nullptr) {
        DNSServiceRefDeallocate(std::exchange(task_, nullptr));
    }
}

void DnsTask::advance() {
    while (task_ != nullptr) {
        pollfd news{DNSServiceRefSockFD(task_), POLLIN, 0};
        if (::poll(&news, 1, 0) <= 0) {
            return;
        }
        if (DNSServiceProcessResult(task_) != kDNSServiceErr_NoError) {
            stop();
        }
    }
}

}  // namespace vw::pairing
