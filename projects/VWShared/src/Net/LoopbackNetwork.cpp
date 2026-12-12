#include <VWShared/Net/LoopbackNetwork.hpp>

namespace vw::net {

LoopbackTransport LoopbackNetwork::attach(PeerId id) {
    auto inbox = std::make_shared<LoopbackTransport::Queue>();
    directory_->insert_or_assign(id, inbox);
    return LoopbackTransport{id, std::move(inbox), directory_};
}

}  // namespace vw::net
