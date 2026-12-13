#pragma once

#include <VWShared/Net/DatagramBatch.hpp>

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>

namespace vw::net {

/// Sends batches beside the step of the world, which need not wait for the system then.
/// Whatever waits leaves before this is gone.
class SendingThread {
public:
    /// What waits at most. The rest is lost, as the next datagrams say it better.
    static constexpr std::size_t kMaxWaiting = 16'384;

    /// `send` empties the batch. It is called in the other thread.
    explicit SendingThread(std::function<void(DatagramBatch&)> send);
    SendingThread(const SendingThread&) = delete;
    SendingThread& operator=(const SendingThread&) = delete;
    ~SendingThread() = default;

    /// Takes all out of the batch. They leave in the order of the calls.
    void post(DatagramBatch& batch);

private:
    void run(const std::stop_token& stop);

    std::function<void(DatagramBatch&)> send_;
    std::mutex mutex_;
    std::condition_variable_any has_some_;
    DatagramBatch waiting_;
    /// The last one, as it uses the others.
    std::jthread thread_;
};

}  // namespace vw::net
