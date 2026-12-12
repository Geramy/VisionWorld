#include <VWNexusNet/Net/NexusSession.hpp>

#include <VWNexusNet/Net/NexusLog.hpp>

#include <LemonadeNexusSDK/ServerDiscovery.hpp>

#include <stdexcept>
#include <utility>

namespace vw::nexus {
namespace {

template <typename Result>
void require(const Result& result, const char* what) {
    if (!result.ok) {
        throw std::runtime_error(std::string{what} + ": " + result.error);
    }
}

}  // namespace

NexusSession::NexusSession(const NetworkSettings& settings, const Device& device)
    : settings_(settings), device_(device), memory_(NetworkMemory::read(device.memory)) {
    NexusLog::silence();
    if (!settings_.ca_file.empty()) {
        lnsdk::set_ca_bundle_path(settings_.ca_file);
    }
}

const NexusClient& NexusSession::join() {
    if (!client_) {
        client_ = find_network();
    }
    if (client_->is_mesh_active() && !client_->mesh_status().needs_rejoin) {
        remember_servers();
        return client_;
    }
    client_->disable_mesh();
    client_->set_session_token("");
    recognise_network();
    require(client_->authenticate_ed25519(), "the Nexus network does not know this device");
    require(client_->join_network(device_.name, ""), "cannot join the Nexus network");
    lnsdk::MeshConfig mesh;
    mesh.listen_port = device_.udp_port;
    client_->enable_mesh(mesh);
    if (!client_->is_mesh_active()) {
        throw std::runtime_error("the tunnel does not open");
    }
    remember_servers();
    return client_;
}

NexusClient NexusSession::find_network() {
    auto server = settings_.server.empty() ? memory_.server : settings_.server;
    if (server.empty()) {
        const auto found =
            lnsdk::discover_servers(settings_.domain, settings_.region, settings_.port);
        require(found, "cannot find the Nexus network");
        server = found.value.front().host;
        auto memory = memory_;
        memory.server = server;
        remember(std::move(memory));
    }
    lnsdk::ServerConfig config;
    config.servers = {{server, settings_.port, true}};
    config.discovery_domain = settings_.domain;
    config.discovery_region = settings_.region;
    auto client = std::make_shared<lnsdk::LemonadeNexusClient>(config);
    client->set_identity(device_.identity);
    client->set_device_name(device_.name);
    return client;
}

void NexusSession::recognise_network() {
    if (is_recognised_) {
        return;
    }
    auto memory = memory_;
    const auto key = settings_.genesis_key.empty() ? memory_.genesis_key : settings_.genesis_key;
    if (key.empty()) {
        const auto found = client_->discover_genesis_key();
        require(found, "cannot recognise the Nexus network");
        memory.genesis_key = found.value.genesis_pubkey;
    } else {
        require(client_->set_genesis_key(key), "the key of the Nexus network is wrong");
        if (key != memory_.genesis_key) {
            memory = {memory_.server, key, 0, {}};
        } else if (memory_.epoch != 0) {
            require(client_->set_epoch_floor(memory_.chain, memory_.epoch),
                    "what is remembered of the Nexus network is wrong");
        }
    }
    remember(std::move(memory));
    is_recognised_ = true;
}

void NexusSession::remember_servers() {
    const auto membership = client_->tier1_membership();
    if (!client_->network_refounded() && !membership.chain.empty() &&
        (membership.epoch > memory_.epoch || membership.chain != memory_.chain)) {
        auto memory = memory_;
        memory.epoch = membership.epoch;
        memory.chain = membership.chain;
        remember(std::move(memory));
    }
}

void NexusSession::remember(NetworkMemory memory) {
    if (memory != memory_) {
        memory.write(device_.memory);
        memory_ = std::move(memory);
    }
}

}  // namespace vw::nexus
