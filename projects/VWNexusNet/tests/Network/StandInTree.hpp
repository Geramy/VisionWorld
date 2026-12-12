#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace vw::nexus::test {

/// Who is in the stand-in network: devices, groups and invites, by the rules of
/// Nexus that matter here. Keys are as Nexus writes them.
class StandInTree {
public:
    using Json = nlohmann::json;

    struct Device {
        std::string id;
        std::string key;
        std::string tunnel_key;
        std::string tunnel_ip;
        std::string group;
        std::string name;
        std::string endpoint;
        Json local_endpoints = Json::array();
    };

    /// A new device is placed in the group of its invite, and without one in a group
    /// of its own. A known one stays where it is. Null when the invite is no good.
    Device* join(const std::string& key, const std::string& tunnel_key, const std::string& name,
                 const std::string& invite);
    [[nodiscard]] Device* find(const std::string& id);
    [[nodiscard]] const std::vector<Device>& devices() const { return devices_; }

    /// Nothing unless `by` is an admin of the group.
    [[nodiscard]] std::optional<std::string> invite(const Device& by, const std::string& group,
                                                    const std::vector<std::string>& permissions);
    /// The group, or nothing when the invite is unknown or used.
    std::optional<std::string> accept(const Device& device, const std::string& invite);
    bool assign(const Device& by, const std::string& group, const std::string& key,
                const std::vector<std::string>& permissions);

    /// Only the owner of its group may, and the device itself.
    bool remove(const Device& by, const std::string& id);

    [[nodiscard]] Json memberships_of(const Device& device) const;
    [[nodiscard]] Json devices_in(const std::string& group, const Device& asking) const;
    /// The devices that `device` may reach or be reached by.
    [[nodiscard]] Json peers_of(const Device& device) const;
    [[nodiscard]] Json members_of(const std::string& group) const;

private:
    using Permissions = std::vector<std::string>;

    struct Group {
        std::string owner;
        std::map<std::string, Permissions> members;
    };
    struct Invite {
        std::string group;
        Permissions permissions;
    };

    /// Whether `device` may open a connection to `other`.
    [[nodiscard]] bool reaches(const Device& device, const Device& other) const;
    [[nodiscard]] bool holds(const std::string& key, const std::string& group,
                             const std::string& permission) const;

    std::vector<Device> devices_;
    std::map<std::string, Group> groups_;
    std::map<std::string, Invite> invites_;
    std::uint32_t next_invite_ = 10'000'000;
    std::uint32_t next_device_ = 2;
};

}  // namespace vw::nexus::test
