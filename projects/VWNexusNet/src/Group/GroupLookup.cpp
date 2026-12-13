#include <VWNexusNet/Group/GroupLookup.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace vw::nexus {
namespace {

/// The group that a device makes when it joins is directly beneath this.
constexpr const char* kTop = "root";

struct Group {
    std::string id;
    std::string parent;
};

std::string text_of(const nlohmann::json& group, const char* name) {
    const auto found = group.find(name);
    return found != group.end() && found->is_string() ? found->get<std::string>() : std::string{};
}

/// All that carry the key of `owner`.
std::vector<Group> with_key(lnsdk::LemonadeNexusClient& client, const PublicKey& owner) {
    const auto answer = client.list_memberships();
    if (!answer.ok) {
        throw std::runtime_error("cannot ask for the groups of this device: " + answer.error);
    }
    std::vector<Group> found;
    const auto groups = answer.value.find("memberships");
    if (groups != answer.value.end() && groups->is_array()) {
        for (const auto& group : *groups) {
            if (group.is_object() && PublicKey::parse(text_of(group, "owner_pubkey")) == owner) {
                found.push_back({text_of(group, "node_id"), text_of(group, "parent_id")});
            }
        }
    }
    return found;
}

std::optional<std::string> at_top(const std::vector<Group>& groups) {
    const auto found = std::ranges::find(groups, kTop, &Group::parent);
    return found != groups.end() ? std::optional{found->id} : std::nullopt;
}

void write(const std::filesystem::path& file, const std::string& group) {
    using std::filesystem::perms;
    auto next = file;
    next += ".new";
    std::ofstream output{next};
    std::error_code error;
    std::filesystem::permissions(next, perms::owner_read | perms::owner_write, error);
    output << group << '\n';
    output.close();
    if (output && !error) {
        std::filesystem::rename(next, file, error);
    }
    if (!output || error) {
        throw std::runtime_error("cannot write " + file.string());
    }
}

}  // namespace

std::optional<std::string> GroupLookup::owned_by(lnsdk::LemonadeNexusClient& client,
                                                 const PublicKey& owner) {
    return at_top(with_key(client, owner));
}

std::string GroupLookup::known(lnsdk::LemonadeNexusClient& client, const PublicKey& owner,
                               const std::filesystem::path& memory) {
    const auto found = owned_by(client, owner);
    if (!std::filesystem::exists(memory)) {
        if (!found) {
            throw std::runtime_error("this identity is in no group of players");
        }
        write(memory, *found);
        return *found;
    }
    std::string group;
    std::ifstream{memory} >> group;
    if (group.empty() || found != group) {
        throw std::runtime_error("the group of the players is not where it was: " +
                                 memory.string() + " says \"" + group +
                                 "\", the network says \"" + found.value_or("") + "\"");
    }
    return group;
}

std::size_t GroupLookup::others(lnsdk::LemonadeNexusClient& client, const PublicKey& owner) {
    const auto groups = with_key(client, owner);
    const auto own = at_top(groups);
    return static_cast<std::size_t>(std::ranges::count_if(groups, [&](const auto& group) {
        return group.id != own && group.parent != own;
    }));
}

}  // namespace vw::nexus
