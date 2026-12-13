#pragma once

#include <dns_sd.h>

namespace vw::pairing {

/// One question or registration at the system's Bonjour service. Its answers come only from
/// within advance(), so nothing needs a lock. It must stay where it is.
class DnsTask {
public:
    DnsTask() = default;
    ~DnsTask() { stop(); }
    DnsTask(const DnsTask&) = delete;
    DnsTask& operator=(const DnsTask&) = delete;

    /// Calls `start(DNSServiceRef*)`, which returns an error number of the system. Ends what
    /// was before. False when the system refuses, as without the person's permission.
    template <typename Start>
    bool start(const Start& start) {
        stop();
        if (start(&task_) != kDNSServiceErr_NoError) {
            task_ = nullptr;
        }
        return is_running();
    }
    void stop();

    /// Lets the system call back with what it has, without waiting.
    void advance();

    [[nodiscard]] bool is_running() const { return task_ != nullptr; }
    [[nodiscard]] DNSServiceRef get() const { return task_; }

private:
    DNSServiceRef task_ = nullptr;
};

}  // namespace vw::pairing
