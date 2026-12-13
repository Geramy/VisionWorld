#include <VWShared/Net/SendingThread.hpp>

#include <utility>

namespace vw::net {

SendingThread::SendingThread(std::function<void(DatagramBatch&)> send)
    : send_(std::move(send)), thread_([this](const std::stop_token& stop) { run(stop); }) {}

void SendingThread::post(DatagramBatch& batch) {
    {
        const std::scoped_lock lock{mutex_};
        if (waiting_.size() == 0) {
            std::swap(waiting_, batch);
        } else if (waiting_.size() + batch.size() <= kMaxWaiting) {
            waiting_.append(batch);
        }
    }
    batch.clear();
    has_some_.notify_one();
}

void SendingThread::run(const std::stop_token& stop) {
    DatagramBatch leaving;
    while (true) {
        {
            std::unique_lock lock{mutex_};
            has_some_.wait(lock, stop, [this] { return waiting_.size() > 0; });
            if (waiting_.size() == 0) {
                return;
            }
            std::swap(leaving, waiting_);
        }
        send_(leaving);
    }
}

}  // namespace vw::net
