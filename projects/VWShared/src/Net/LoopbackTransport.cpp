#include <VWShared/Net/LoopbackTransport.hpp>

#include <algorithm>

namespace vw::net {

std::pair<LoopbackTransport, LoopbackTransport> LoopbackTransport::make_pair(PeerId first_id,
                                                                             PeerId second_id) {
    auto to_first = std::make_shared<Queue>();
    auto to_second = std::make_shared<Queue>();
    return {LoopbackTransport{second_id, to_first, to_second},
            LoopbackTransport{first_id, to_second, to_first}};
}

LoopbackTransport::LoopbackTransport(PeerId remote, std::shared_ptr<Queue> inbox,
                                     std::weak_ptr<Queue> outbox)
    : remote_(remote), inbox_(std::move(inbox)), outbox_(std::move(outbox)) {}

bool LoopbackTransport::do_send(PeerId to, packets::Channel channel, ByteBuffer frame) {
    const auto outbox = outbox_.lock();
    if (!outbox || to != remote_) {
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
    outbox->push_back({channel, std::move(frame)});
    return true;
}

}  // namespace vw::net
