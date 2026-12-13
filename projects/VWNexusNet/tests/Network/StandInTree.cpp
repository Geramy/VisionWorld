#include "StandInTree.hpp"

#include <algorithm>

namespace vw::nexus::test {

StandInTree::Device* StandInTree::join(const std::string& key, const std::string& tunnel_key,
                                       const std::string& name, const std::string& invite,
                                       bool is_tier3) {
    for (auto& device : devices_) {
        if (device.key == key) {
            device.tunnel_key = tunnel_key;
            return &device;
        }
    }
    const auto number = std::to_string(next_device_++);
    auto group = "group-" + number;
    if (invite.empty()) {
        groups_[group] = {key, {{key, {"read", "admin"}}}};
    } else {
        const auto found = invites_.extract(invite);
        if (found.empty()) {
            return nullptr;
        }
        group = found.mapped().group;
        auto& permissions = groups_.at(group).members[key] = found.mapped().permissions;
        permissions.emplace_back("read");
    }
    return &devices_.emplace_back(Device{"device-" + number, key, tunnel_key, "10.64.0." + number,
                                         group, name, "", Json::array(), is_tier3});
}

StandInTree::Device* StandInTree::find(const std::string& id) {
    const auto found = std::ranges::find(devices_, id, &Device::id);
    return found == devices_.end() ? nullptr : &*found;
}

std::optional<std::string> StandInTree::invite(const Device& by, const std::string& group,
                                               const std::vector<std::string>& permissions) {
    if (!administers(by.key, group)) {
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
    if (!administers(by.key, group) || (by.key == key && holds(key, group, "admin")) ||
        (!permissions.empty() && !has_joined_in(key, group))) {
        return false;
    }
    if (permissions.empty()) {
        groups_.at(group).members.erase(key);
    } else {
        groups_.at(group).members[key] = permissions;
    }
    return true;
}

bool StandInTree::remove(const Device& by, const std::string& id) {
    if (const auto found = groups_.find(id); found != groups_.end()) {
        if (!administers(by.key, id)) {
            return false;
        }
        const auto gone = groups_.extract(found).mapped();
        for (auto& [other, group] : groups_) {
            if ((other == gone.parent || group.parent == gone.parent) && group.owner != gone.owner) {
                group.members.erase(gone.owner);
            }
        }
        return true;
    }
    const auto found = std::ranges::find(devices_, id, &Device::id);
    if (found == devices_.end() || (by.id != id && !administers(by.key, found->group))) {
        return false;
    }
    groups_.at(found->group).members.erase(found->key);
    devices_.erase(found);
    return true;
}

StandInTree::Json StandInTree::memberships_of(const Device& device) const {
    auto list = Json::array();
    for (const auto& [id, group] : groups_) {
        const auto member = group.members.find(device.key);
        if (member != group.members.end() || group.owner == device.key || id == device.group) {
            list.push_back(
                {{"node_id", id},
                 {"parent_id", group.parent},
                 {"owner_pubkey", group.owner},
                 {"role", is_in(device.group, id) ? "home" : "member"},
                 {"permissions",
                  member == group.members.end() ? Permissions{} : member->second}});
        }
    }
    return {{"memberships", list}};
}

StandInTree::Json StandInTree::devices_in(const std::string& group, const Device& asking) const {
    auto list = Json::array();
    for (const auto& device : devices_) {
        // Nexus also walks into the groups inside it that the asking one may read.
        const auto is_beneath = is_in(device.group, group);
        const auto is_member = !is_beneath;
        if (is_beneath ? !reads(asking.key, device.group) || !reads(asking.key, group)
                       : !reads(asking.key, group) || !connects(device.key, group)) {
            continue;
        }
        list.push_back({{"node_id", device.id},
                        {"device_name", device.name},
                        {"tunnel_ip", device.tunnel_ip + "/32"},
                        {"mgmt_pubkey", device.key},
                        {"parent_id", device.group},
                        {"group_id", is_beneath ? device.group : group},
                        {"is_inference", device.is_tier3},
                        {"admin", administers(device.key, is_beneath ? device.group : group)},
                        {"member", is_member},
                        {"is_self", device.id == asking.id},
                        {"can_connect", reaches(asking, device)}});
    }
    return {{"group_id", group}, {"devices", list}};
}

StandInTree::Json StandInTree::peers_of(const Device& device) const {
    auto list = Json::array();
    for (const auto& other : devices_) {
        if (reaches(device, other) || reaches(other, device)) {
            list.push_back({{"node_id", other.id},
                            {"mesh_pubkey", other.tunnel_key},
                            {"tunnel_ip", other.tunnel_ip + "/32"},
                            {"endpoint", other.endpoint},
                            {"local_endpoints", other.local_endpoints},
                            {"mgmt_pubkey", other.key},
                            {"peer_permissions", rights_of(other.key, device.group)},
                            {"last_seen", 0},
                            {"is_online", true}});
        }
    }
    return list;
}

StandInTree::Permissions StandInTree::rights_of(const std::string& key,
                                                const std::string& group) const {
    Permissions rights;
    for (auto there = groups_.find(group); there != groups_.end();
         there = groups_.find(there->second.parent)) {
        if (const auto member = there->second.members.find(key); member != there->second.members.end()) {
            rights.insert(rights.end(), member->second.begin(), member->second.end());
        }
    }
    return rights;
}

StandInTree::Json StandInTree::members_of(const std::string& group) const {
    auto list = Json::array();
    for (const auto& [key, permissions] : groups_.at(group).members) {
        list.push_back({{"management_pubkey", key}, {"permissions", permissions}});
    }
    return {{"id", group}, {"type", "customer"}, {"assignments", list}};
}

bool StandInTree::make_group(const Device& by, const std::string& id, const std::string& parent,
                             const std::string& name, const std::string& owner) {
    if (!holds(by.key, parent, "add_child") || groups_.contains(id)) {
        return false;
    }
    groups_[id] = {owner, {}, parent, name};
    return true;
}

StandInTree::Json StandInTree::groups_in(const std::string& parent) const {
    auto list = Json::array();
    for (const auto& [id, group] : groups_) {
        if (group.parent == parent) {
            list.push_back({{"id", id},
                            {"parent_id", parent},
                            {"type", "customer"},
                            {"hostname", group.name}});
        }
    }
    return list;
}

bool StandInTree::reaches(const Device& device, const Device& other) const {
    return device.id != other.id &&
           (device.group == other.group || connects(device.key, other.group));
}

bool StandInTree::is_in(const std::string& group, const std::string& other) const {
    const auto found = groups_.find(group);
    return group == other ||
           (found != groups_.end() && is_in(found->second.parent, other));
}

bool StandInTree::has_joined_in(const std::string& key, const std::string& group) const {
    // Nexus looks from the group on which the one who assigns is an admin.
    const auto found = groups_.find(group);
    const auto top = found != groups_.end() && groups_.contains(found->second.parent)
                         ? found->second.parent
                         : group;
    return std::ranges::any_of(devices_, [&](const auto& device) {
        return device.key == key && is_in(device.group, top);
    }) || std::ranges::any_of(groups_, [&](const auto& entry) {
        return entry.second.owner == key && is_in(entry.first, top);
    });
}

bool StandInTree::administers(const std::string& key, const std::string& group) const {
    const auto found = groups_.find(group);
    return found != groups_.end() &&
           (holds(key, group, "admin") || administers(key, found->second.parent));
}

bool StandInTree::connects(const std::string& key, const std::string& group) const {
    const auto found = groups_.find(group);
    if (found == groups_.end()) {
        return false;
    }
    const auto member = found->second.members.find(key);
    return (member != found->second.members.end() &&
            std::ranges::find(member->second, "connect_private") != member->second.end()) ||
           connects(key, found->second.parent);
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
