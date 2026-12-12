#include <VWNexusNet/Group/GroupOwner.hpp>

#include <VWNexusNet/Group/GroupLookup.hpp>

#include <nlohmann/json.hpp>

#include <stdexcept>
#include <utility>

namespace vw::nexus {
namespace {

/// An app uses its code at once, but Nexus lets none end sooner than this.
constexpr std::uint32_t kInviteSeconds = 60;

}  // namespace

GroupOwner::GroupOwner(NexusClient client, const PublicKey& identity) : client_(std::move(client)) {
    auto group = GroupLookup::owned_by(*client_, identity);
    if (!group) {
        throw std::runtime_error("this identity has no group of its own");
    }
    group_ = *std::move(group);
}

std::optional<std::string> GroupOwner::issue_invite() {
    const auto made =
        client_->create_link_token(kInviteSeconds, group_, {"read", "connect_private"});
    if (!made.ok) {
        return std::nullopt;
    }
    const auto token = made.value.find("link_token");
    return token != made.value.end() && token->is_string()
               ? std::optional{token->get<std::string>()}
               : std::nullopt;
}

std::vector<PublicKey> GroupOwner::remove(const BanList& list) {
    std::vector<PublicKey> removed;
    if (list.is_empty()) {
        return removed;
    }
    const auto members = client_->get_group_members(group_);
    for (const auto& member : members.value) {
        const auto device = PublicKey::parse(member.management_pubkey);
        if (device && list.has(*device) &&
            client_->remove_group_member(group_, member.management_pubkey).ok) {
            removed.push_back(*device);
        }
    }
    if (!removed.empty()) {
        client_->refresh_mesh_peers();
    }
    return removed;
}

}  // namespace vw::nexus
