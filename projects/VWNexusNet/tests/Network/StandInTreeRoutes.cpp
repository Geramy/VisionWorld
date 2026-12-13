#include "StandInNetwork.hpp"

namespace vw::nexus::test {

/// What devices ask and change about groups.
void StandInNetwork::add_tree_routes() {
    using Device = StandInTree::Device;
    private_->Get("/api/tree/memberships", for_device([this](Device& device, auto&, auto&) {
        return std::optional{tree_.memberships_of(device)};
    }, false));
    private_->Get("/api/tree/devices/(.+)", for_device([this](Device& device, auto&, auto& id) {
        return std::optional{tree_.devices_in(id, device)};
    }, false));
    private_->Get("/api/tree/children/(.+)", for_device([this](Device&, auto&, auto& id) {
        return std::optional{tree_.groups_in(id)};
    }, false));
    private_->Post("/api/tree/delta", for_device([this](Device& device, const Json& body, auto&) {
        const auto& node = body.at("node_data");
        return tree_.make_group(device, node.at("id"), node.at("parent_id"), node.at("hostname"),
                                node.at("mgmt_pubkey"))
                   ? std::optional<Json>{{{"success", true}}}
                   : std::nullopt;
    }, true));
    private_->Post("/api/tree/node", for_device([this](Device& device, const Json& body, auto&) {
        const auto id = "node-" + device.id;
        return tree_.make_group(device, id, body.at("parent_id"), body.value("hostname", ""),
                                device.key)
                   ? std::optional<Json>{{{"success", true}, {"node_id", id}}}
                   : std::nullopt;
    }, true));
    private_->Get("/api/tree/node/(.+)", for_device([this](Device&, auto&, auto& id) {
        if (const auto* const device = tree_.find(id)) {
            return std::optional<Json>{{{"id", id},
                                        {"parent_id", device->group},
                                        {"type", "endpoint"},
                                        {"is_inference", device->is_tier3},
                                        {"assignments", Json::array()}}};
        }
        return std::optional{tree_.members_of(id)};
    }, false));
    private_->Post("/api/tree/node/assignments/(.+)",
                   for_device([this](Device& device, const Json& body, auto& id) {
        return tree_.assign(device, id, body.at("pubkey"), body.at("permissions"))
                   ? std::optional<Json>{{{"success", true}, {"node_id", id}}}
                   : std::nullopt;
    }, true));
    private_->Post("/api/tree/node/delete/(.+)",
                   for_device([this](Device& device, auto&, auto& id) {
        return tree_.remove(device, id) ? std::optional<Json>{{{"success", true}}} : std::nullopt;
    }, true));
    private_->Post("/api/link/token", for_device([this](Device& device, const Json& body, auto&) {
        const auto code = tree_.invite(device, body.at("target_node_id"), body.at("permissions"));
        return code ? std::optional<Json>{{{"link_token", *code}}} : std::nullopt;
    }, false));
    private_->Post("/api/link/accept", for_device([this](Device& device, const Json& body, auto&) {
        const auto group = tree_.accept(device, body.at("link_token"));
        return group ? std::optional<Json>{{{"success", true}, {"node_id", *group},
                                            {"status", "member"}}}
                     : std::nullopt;
    }, true));
}

}  // namespace vw::nexus::test
