#include <VWShared/Net/LoopbackTransport.hpp>

#include <algorithm>

namespace vw::net {

LoopbackTransport::LoopbackTransport(PeerId self, std::shared_ptr<Queue> inbox,
                                     std::shared_ptr<Directory> directory)
    : self_(self), inbox_(std::move(inbox)), directory_(std::move(directory)) {}

bool LoopbackTransport::do_send(PeerId to, packets::Channel channel, ByteBuffer frame) {
    const auto entry = directory_->find(to);
    const auto outbox = entry == directory_->end() ? nullptr : entry->second.inbox.lock();
    if (!outbox || has_refused(to)) {
        return false;
    }

    if (channel == packets::Channel::Unreliable) {
        const auto is_unreliable = [this](const Message& message) {
            return message.from == self_ && message.channel == packets::Channel::Unreliable;
        };
        if (std::ranges::count_if(*outbox, is_unreliable) >=
            static_cast<std::ptrdiff_t>(kMaxQueuedUnreliable)) {
            outbox->erase(std::ranges::find_if(*outbox, is_unreliable));
        }
    }
    outbox->push_back({self_, channel, std::move(frame)});
    return true;
}

void LoopbackTransport::do_drop(PeerId peer) {
    if (const auto entry = directory_->find(peer); entry != directory_->end()) {
        entry->second.refused_by.insert(self_);
    }
}

bool LoopbackTransport::has_refused(PeerId peer) const {
    const auto entry = directory_->find(peer);
    return entry != directory_->end() && entry->second.refused_by.contains(self_);
}

std::string LoopbackTransport::do_origin_of(PeerId peer) const {
    const auto entry = directory_->find(peer);
    return entry == directory_->end() ? std::string{} : entry->second.origin;
}

}  // namespace vw::net
