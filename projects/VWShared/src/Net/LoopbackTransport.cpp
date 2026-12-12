#include <VWShared/Net/LoopbackTransport.hpp>

#include <algorithm>

namespace vw::net {

LoopbackTransport::LoopbackTransport(PeerId self, std::shared_ptr<Queue> inbox,
                                     std::shared_ptr<const Directory> directory)
    : self_(self), inbox_(std::move(inbox)), directory_(std::move(directory)) {}

bool LoopbackTransport::do_send(PeerId to, packets::Channel channel, ByteBuffer frame) {
    const auto entry = directory_->find(to);
    const auto outbox = entry == directory_->end() ? nullptr : entry->second.lock();
    if (!outbox) {
        return false;
    }

    if (channel == packets::Channel::Unreliable) {
        const auto is_unreliable = [](const Message& message) {
            return message.channel == packets::Channel::Unreliable;
        };
        if (std::ranges::count_if(*outbox, is_unreliable) >=
            static_cast<std::ptrdiff_t>(kMaxQueuedUnreliable)) {
            outbox->erase(std::ranges::find_if(*outbox, is_unreliable));
        }
    }
    outbox->push_back({self_, channel, std::move(frame)});
    return true;
}

}  // namespace vw::net
