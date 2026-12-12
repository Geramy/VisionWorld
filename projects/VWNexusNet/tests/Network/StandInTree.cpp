#include "StandInTree.hpp"

#include <algorithm>

namespace vw::nexus::test {

StandInTree::Device& StandInTree::join(const std::string& key, const std::string& tunnel_key,
                                       const std::string& name) {
    for (auto& device : devices_) {
        if (device.key == key) {
            device.tunnel_key = tunnel_key;
            return device;
        }
    }
    const auto number = std::to_string(devices_.size() + 2);
    groups_["group-" + number] = {key, {{key, {"read", "admin"}}}};
    return devices_.emplace_back(Device{"device-" + number, key, tunnel_key, "10.64.0." + number,
                                        "group-" + number, name, "", Json::array()});
}

StandInTree::Device* StandInTree::find(const std::string& id) {
    const auto found = std::ranges::find(devices_, id, &Device::id);
    return found == devices_.end() ? nullptr : &*found;
}

std::optional<std::string> StandInTree::invite(const Device& by, const std::string& group,
                                               const std::vector<std::string>& permissions) {
    if (!holds(by.key, group, "admin")) {
        return std::nullopt;
    }
    const auto code = std::to_string(next_invite_++);
    invites_[code] = {group, permissions};
    return code;
}

std::optional<std::string> StandInTree::accept(const Device& device, const std::string& invite) {
    const auto found = invites_.extract(invite);
    if (found.empty()) {
        return std::nullopt;
    }
    const auto& [group, permissions] = found.mapped();
    groups_.at(group).members[device.key] = permissions;
    return group;
}

bool StandInTree::assign(const Device& by, const std::string& group, const std::string& key,
                         const std::vector<std::string>& permissions) {
    if (!holds(by.key, group, "admin")) {
        return false;
    }
    if (permissions.empty()) {
        groups_.at(group).members.erase(key);
    } else {
        groups_.at(group).members[key] = permissions;
    }
    return true;
}

StandInTree::Json StandInTree::memberships_of(const Device& device) const {
    auto list = Json::array();
    for (const auto& [id, group] : groups_) {
        if (const auto member = group.members.find(device.key); member != group.members.end()) {
            list.push_back({{"node_id", id},
                            {"owner_pubkey", group.owner},
                            {"role", id == device.group ? "home" : "member"},
                            {"permissions", member->second}});
        }
    }
    return {{"memberships", list}};
}

StandInTree::Json StandInTree::devices_in(const std::string& group, const Device& asking) const {
    auto list = Json::array();
    for (const auto& device : devices_) {
        const auto is_member = device.group != group;
        if (!holds(asking.key, group, "read") || (is_member && !holds(device.key, group, "read"))) {
            continue;
        }
        const auto is_self = device.id == asking.id;
        const auto may_connect = holds(asking.key, device.group, "connect_private");
        list.push_back({{"node_id", device.id},
                        {"device_name", device.name},
                        {"tunnel_ip", device.tunnel_ip + "/32"},
                        {"mgmt_pubkey", device.key},
                        {"parent_id", device.group},
                        {"group_id", group},
                        {"member", is_member},
                        {"is_self", is_self},
                        {"can_connect", !is_self && may_connect}});
    }
    return {{"group_id", group}, {"devices", list}};
}

StandInTree::Json StandInTree::peers_of(const Device& device) const {
    auto list = Json::array();
    for (const auto& other : devices_) {
        const auto is_linked = holds(device.key, other.group, "connect_private") ||
                               holds(other.key, device.group, "connect_private");
        if (other.id != device.id && is_linked) {
            list.push_back({{"node_id", other.id},
                            {"mesh_pubkey", other.tunnel_key},
                            {"tunnel_ip", other.tunnel_ip + "/32"},
                            {"endpoint", other.endpoint},
                            {"local_endpoints", other.local_endpoints},
                            {"mgmt_pubkey", other.key},
                            {"last_seen", 0},
                            {"is_online", true}});
        }
    }
    return list;
}

StandInTree::Json StandInTree::members_of(const std::string& group) const {
    auto list = Json::array();
    for (const auto& [key, permissions] : groups_.at(group).members) {
        list.push_back({{"management_pubkey", key}, {"permissions", permissions}});
    }
    return {{"id", group}, {"type", "customer"}, {"assignments", list}};
}

bool StandInTree::holds(const std::string& key, const std::string& group,
                        const std::string& permission) const {
    const auto found = groups_.find(group);
    if (found == groups_.end()) {
        return false;
    }
    const auto member = found->second.members.find(key);
    return member != found->second.members.end() &&
           std::ranges::any_of(member->second, [&](const auto& held) {
               return held == permission || held == "admin";
           });
}

}  // namespace vw::nexus::test
