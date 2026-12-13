#include <VWNexusNet/Group/MachineGroup.hpp>

#include <nlohmann/json.hpp>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace vw::nexus {
namespace {

/// The shortest that Nexus allows is a minute. Somebody carries this code by hand.
constexpr std::uint32_t kInviteSeconds = 600;

/// As Nexus writes it.
std::string text_of(const PublicKey& key) {
    const std::vector<std::uint8_t> bytes{key.bytes().begin(), key.bytes().end()};
    return "ed25519:" + lnsdk::Identity::to_base64(bytes);
}

template <typename Result>
void require(const Result& result, const std::string& what) {
    if (!result.ok) {
        throw std::runtime_error("cannot ask for " + what + ": " + result.error);
    }
}

}  // namespace

const MachineGroup::Permissions MachineGroup::kAdmin{"admin",       "read",      "write",
                                                     "add_child",   "edit_node", "delete_node"};
const MachineGroup::Permissions MachineGroup::kColleague{"read", "connect_private"};
const MachineGroup::Permissions MachineGroup::kLook{"read"};

MachineGroup::MachineGroup(NexusClient client, std::string parent, std::string name,
                           std::filesystem::path memory)
    : client_(std::move(client)),
      parent_(std::move(parent)),
      name_(std::move(name)),
      memory_(std::move(memory)) {
    std::ifstream{memory_} >> group_;
}

// Only an admin of the players' group can make another group inside it. But an admin of
// one of them can give it the name of the other.
std::string MachineGroup::find() const {
    const auto children = client_->get_children(parent_);
    require(children, "the groups of the machines");
    std::string found;
    for (const auto& node : children.value) {
        if (node.type != lnsdk::NodeType::Customer ||
            (group_.empty() ? node.hostname != name_ : node.id != group_)) {
            continue;
        }
        if (!found.empty()) {
            throw std::runtime_error("WARNING: two groups are called \"" + name_ +
                                     "\". Write the right one into " + memory_.string());
        }
        found = node.id;
    }
    return found;
}

void MachineGroup::remember(const std::string& group) {
    group_ = group;
    if (!memory_.empty() && !(std::ofstream{memory_} << group << '\n' << std::flush)) {
        throw std::runtime_error("cannot write " + memory_.string());
    }
}

// The short way of the SDK gives each identity one such group only, so this names it. The
// name sorts behind that of the players' group, which older keepers take the first of, and
// nobody can guess it and take it before.
bool MachineGroup::make(const PublicKey& founder) {
    std::array<char, 17> chance{};
    static_cast<void>(std::snprintf(chance.data(), chance.size(), "%08x%08x", ::arc4random(),
                                    ::arc4random()));
    lnsdk::TreeDelta delta;
    delta.operation = "create_node";
    delta.node_data.id = std::string{"vision-world-machines-"} + chance.data();
    delta.target_node_id = delta.node_data.id;
    delta.node_data.parent_id = parent_;
    delta.node_data.type = lnsdk::NodeType::Customer;
    delta.node_data.hostname = name_;
    delta.node_data.mgmt_pubkey = text_of(founder);
    return client_->submit_delta(delta).ok;
}

std::optional<std::string> MachineGroup::invite(const PublicKey& founder) {
    if (!exists()) {
        if (!make(founder) || !exists()) {
            return std::nullopt;
        }
    }
    const auto made = client_->create_link_token(kInviteSeconds, group_, {"read"});
    if (!made.ok) {
        return std::nullopt;
    }
    const auto token = made.value.find("link_token");
    return token != made.value.end() && token->is_string()
               ? std::optional{token->get<std::string>()}
               : std::nullopt;
}

bool MachineGroup::exists() {
    const auto found = find();
    if (found.empty() && !group_.empty()) {
        throw std::runtime_error("WARNING: the group \"" + name_ +
                                 "\" is gone from its place. One of its admins must have "
                                 "moved or removed it");
    }
    if (found != group_) {
        remember(found);
    }
    return !group_.empty();
}

std::vector<MachineGroup::Machine> MachineGroup::machines() {
    std::vector<Machine> machines;
    if (!exists()) {
        return machines;
    }
    const auto devices = client_->get_group_devices(group_);
    require(devices, "the machines in " + name_);
    for (const auto& device : devices.value) {
        if (const auto key = PublicKey::parse(device.mgmt_pubkey); key && !device.member) {
            machines.push_back({*key, device.node_id, device.device_name, device.is_inference, device.admin});
        }
    }
    return machines;
}

std::vector<MachineGroup::Entry> MachineGroup::entries() {
    return exists() ? entries_of(*client_, group_) : std::vector<Entry>{};
}

bool MachineGroup::remove(const Machine& machine) {
    return client_->delete_node(machine.node).ok;
}

bool MachineGroup::assign(const PublicKey& key, const Permissions& permissions) {
    return !group_.empty() && assign_in(*client_, group_, key, permissions);
}

std::vector<MachineGroup::Entry> MachineGroup::entries_of(lnsdk::LemonadeNexusClient& client,
                                                          const std::string& group) {
    const auto members = client.get_group_members(group);
    require(members, "the rights in a group");
    std::vector<Entry> entries;
    for (const auto& member : members.value) {
        if (const auto key = PublicKey::parse(member.management_pubkey)) {
            entries.push_back({*key, member.permissions});
        }
    }
    return entries;
}

bool MachineGroup::assign_in(lnsdk::LemonadeNexusClient& client, const std::string& group,
                             const PublicKey& key, const Permissions& permissions) {
    return client.set_member_permissions(group, text_of(key), permissions).ok;
}

}  // namespace vw::nexus
