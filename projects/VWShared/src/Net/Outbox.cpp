#include <VWShared/Net/Outbox.hpp>

namespace vw::net {

void Outbox::flush() {
    if (!thread_ && batch_.size() >= kWorthAThread) {
        thread_ = std::make_unique<SendingThread>(send_);
    }
    if (thread_) {
        // Also few, as more may still be leaving that came before them.
        thread_->post(batch_);
    } else if (batch_.size() > 0) {
        send_(batch_);
    }
}

}  // namespace vw::net
