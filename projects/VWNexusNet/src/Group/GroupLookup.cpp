#include <VWNexusNet/Group/GroupLookup.hpp>

#include <nlohmann/json.hpp>

#include <stdexcept>

namespace vw::nexus {
namespace {

std::string text_of(const nlohmann::json& group, const char* name) {
    const auto found = group.find(name);
    return found != group.end() && found->is_string() ? found->get<std::string>() : std::string{};
}

}  // namespace

std::optional<std::string> GroupLookup::owned_by(lnsdk::LemonadeNexusClient& client,
                                                 const PublicKey& owner) {
    const auto answer = client.list_memberships();
    if (!answer.ok) {
        throw std::runtime_error("cannot ask for the groups of this device: " + answer.error);
    }
    const auto groups = answer.value.find("memberships");
    if (groups != answer.value.end() && groups->is_array()) {
        for (const auto& group : *groups) {
            if (group.is_object() && PublicKey::parse(text_of(group, "owner_pubkey")) == owner) {
                return text_of(group, "node_id");
            }
        }
    }
    return std::nullopt;
}

}  // namespace vw::nexus
