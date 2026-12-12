#include <VWNexusNet/Desk/GroupDesk.hpp>

namespace vw::nexus {

GroupDesk::GroupDesk(const NexusClient& client, const lnsdk::Identity& owner,
                     const Options& options)
    : bans_(options.bans),
      owner_(client, PublicKey{owner.public_key()}),
      desk_([this] { return owner_.issue_invite(); }, options.limits),
      server_(desk_, owner, options.address, options.port, {}) {}

std::vector<PublicKey> GroupDesk::apply_bans() {
    return owner_.remove(BanList::read(bans_));
}

}  // namespace vw::nexus
