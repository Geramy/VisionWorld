#include <VWNexusNet/Group/MachineView.hpp>

#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Group/MachineGroup.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <stdexcept>

namespace vw::nexus {
namespace {

constexpr const char* kTrial = "trial of a right";

}  // namespace

std::vector<std::string> MachineView::administered() {
    const auto answer = client_->list_memberships();
    if (!answer.ok) {
        throw std::runtime_error("cannot ask for the groups of this machine: " + answer.error);
    }
    std::vector<std::string> groups;
    for (const auto& group : answer.value.value("memberships", nlohmann::json::array())) {
        const auto rights = group.value("permissions", std::vector<std::string>{});
        if (std::ranges::find(rights, "admin") != rights.end()) {
            groups.push_back(group.value("node_id", std::string{}));
        }
    }
    return groups;
}

std::string MachineView::lacks_as_helper() {
    const auto node = client_->get_tree_node(client_->node_id());
    if (!node.ok) {
        throw std::runtime_error("cannot ask for this machine: " + node.error);
    }
    const auto groups = administered();
    const auto is_admin = std::ranges::find(groups, node.value.parent_id) != groups.end();
    if (!node.value.is_inference) {
        return is_admin ? "It joined as Tier 4. It has to leave and join anew as Tier 3"
                        : "It is neither Tier 3 nor admin of the world servers";
    }
    return is_admin ? "" : "It is Tier 3, but no admin of the world servers";
}

std::string MachineView::lacks_as_spare() {
    const auto groups = administered();
    if (!GroupLookup::owned_by(*client_, founder_)) {
        return "It is no admin of the players' group";
    }
    const auto players = GroupLookup::known(*client_, founder_, memory_);
    return std::ranges::find(groups, players) != groups.end()
               ? ""
               : "It is no admin of the players' group";
}

bool MachineView::tries_right_in(const std::string& group) {
    lnsdk::TreeNode node;
    node.type = lnsdk::NodeType::Customer;
    node.hostname = kTrial;
    const auto made = client_->create_child_node(group, node);
    return made.ok && client_->delete_node(made.value.node_id).ok;
}

bool MachineView::tries_right_over_machines() {
    if (!lacks_as_spare().empty()) {
        return false;
    }
    MachineGroup machines{client_, GroupLookup::known(*client_, founder_, memory_),
                          MachineGroup::kWorldServers};
    for (const auto& entry : machines.entries()) {
        if (entry.permissions.size() == MachineGroup::kColleague.size()) {
            const auto is_taken = machines.assign(entry.key, {"read"});
            return machines.assign(entry.key, entry.permissions) && is_taken;
        }
    }
    return false;
}

}  // namespace vw::nexus
