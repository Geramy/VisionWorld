#include <VWShared/Net/LoopbackNetwork.hpp>

namespace vw::net {

LoopbackTransport LoopbackNetwork::attach(PeerId id, std::string origin) {
    auto inbox = std::make_shared<LoopbackTransport::Queue>();
    directory_->insert_or_assign(id, LoopbackTransport::Member{inbox, std::move(origin), {}});
    return LoopbackTransport{id, std::move(inbox), directory_};
}

}  // namespace vw::net
