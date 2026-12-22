#include <VWNexusNet/Net/NexusSession.hpp>

#include <VWNexusNet/Net/NetworkSeal.hpp>
#include <VWNexusNet/Net/NexusLog.hpp>
#include <VWNexusNet/Net/RootCertificates.hpp>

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

/// By then the SDK has had its first answers from the network.
constexpr std::chrono::seconds kSettled{4};
constexpr std::chrono::seconds kRenewRetry{60};

}  // namespace

NexusSession::NexusSession(const NetworkSettings& settings, const Device& device)
    : settings_(settings), device_(device), memory_(NetworkMemory::read(device.memory)) {
    NexusLog::silence();
    if (!settings_.ca_file.empty()) {
        RootCertificates::trust(settings_.ca_file);
    }
}

const NexusClient& NexusSession::join() {
    if (!client_) {
        tell("Looking for the Nexus network");
        client_ = find_network();
        set_sleeper(std::make_shared<const NexusClient>(client_));
    }
    if (is_open()) {
        remember_servers();
        look_for_early_arrivals();
        renew_session_if_due();
        return client_;
    }
    client_->disable_mesh();
    client_->set_session_token("");
    tell("Logging in to the Nexus network");
    recognise_network();
    require(client_->authenticate_ed25519(), "the Nexus network does not know this device");
    authenticated_at_ = std::chrono::steady_clock::now();
    renew_tried_at_ = {};
    const auto checked = client_->tier1_verified_age().value_or(std::chrono::milliseconds{});
    tell("Nexus let this device log in, " + std::to_string(checked.count()) +
         " ms after its servers were checked");
    use_invite();
    require(client_->join_network(device_.name, ""), "cannot join the Nexus network");
    tell("Joined the Nexus network");
    auto memory = memory_;
    memory.has_joined = true;
    remember(std::move(memory));
    lnsdk::MeshConfig mesh;
    mesh.listen_port = device_.udp_port;
    if (device_.hides_address) {
        mesh.stun_refresh_interval_sec = 0;
        mesh.relay_only = true;
    }
    mesh.permitted_peers_only = device_.is_for_members;
    mesh.online_peers_only = device_.is_for_members;
    client_->enable_mesh(mesh);
    if (!client_->is_mesh_active()) {
        throw std::runtime_error("the tunnel does not open");
    }
    tell("The tunnel is open");
    opened_at_ = std::chrono::steady_clock::now();
    has_looked_again_ = false;
    remember_servers();
    return client_;
}

void NexusSession::sleep() {
    if (const auto client = sleeper()) { (*client)->suspend(); }
}

void NexusSession::wake() {
    if (const auto client = sleeper()) { (*client)->resume(); }
}

std::shared_ptr<const NexusClient> NexusSession::sleeper() const {
    const std::scoped_lock lock{sleeper_mutex_};
    return sleeper_;
}

void NexusSession::set_sleeper(std::shared_ptr<const NexusClient> sleeper) {
    const std::scoped_lock lock{sleeper_mutex_};
    sleeper_ = std::move(sleeper);
}

bool NexusSession::go_on() {
    if (!is_open()) { return false; }
    if (!is_shared()) {
        tell("Waking the tunnel");
        wake();
    }
    return true;
}

void NexusSession::start_again() {
    if (!client_ || is_shared()) { return; }
    tell("Joining the Nexus network anew");
    set_sleeper(nullptr);
    client_->disable_mesh();
    client_.reset();
    is_recognised_ = false;
}

bool NexusSession::is_open() const {
    return client_ && client_->is_mesh_active() && !client_->mesh_status().needs_rejoin;
}

// The session itself holds it twice.
bool NexusSession::is_shared() const { return client_.use_count() > 2; }

void NexusSession::tell(std::string_view step) const {
    if (device_.on_step) {
        device_.on_step(step);
    }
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
    client->set_inference_node(device_.is_server);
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
            memory = {memory_.server, key, 0, {}, false, {}};
        } else if (memory_.epoch != 0) {
            is_sealed_ = NetworkSeal::is_good(device_.identity, memory_);
            require(client_->set_epoch_floor(memory_.chain, memory_.epoch,
                                             is_sealed_ ? memory_.anchor : std::string{}),
                    "what is remembered of the Nexus network is wrong");
        }
    }
    remember(std::move(memory));
    is_recognised_ = true;
}

// An empty invite would let the device join into a group of its own, for good.
void NexusSession::use_invite() {
    auto invite = std::string{};
    if (device_.invite && !memory_.has_joined) {
        invite = device_.invite();
        if (invite.empty()) {
            throw std::runtime_error("there is no invite");
        }
    }
    if (!client_->set_link_token(invite)) {
        throw std::runtime_error("the invite is none");
    }
}

void NexusSession::remember_servers() {
    const auto membership = client_->tier1_membership();
    if (!client_->network_refounded() && !membership.chain.empty() &&
        (membership.epoch > memory_.epoch || membership.chain != memory_.chain ||
         membership.anchor != memory_.anchor || !is_sealed_)) {
        auto memory = memory_;
        memory.epoch = membership.epoch;
        memory.chain = membership.chain;
        memory.anchor = membership.anchor;
        memory.seal = NetworkSeal::make(device_.identity, memory);
        remember(std::move(memory));
        is_sealed_ = true;
    }
}

// The SDK reads the list of devices when the tunnel opens, and then follows what
// changes from its first heartbeat on. It would miss who came in between for 30 s.
void NexusSession::look_for_early_arrivals() {
    if (!has_looked_again_ && std::chrono::steady_clock::now() - opened_at_ >= kSettled) {
        has_looked_again_ = true;
        client_->refresh_mesh_peers();
    }
}

void NexusSession::renew_session_if_due() {
    const auto now = std::chrono::steady_clock::now();
    if (now - authenticated_at_ < device_.session_renew_after ||
        (renew_tried_at_ != std::chrono::steady_clock::time_point{} && now - renew_tried_at_ < kRenewRetry)) {
        return;
    }
    renew_tried_at_ = now;
    if (client_->authenticate_ed25519().ok) {
        authenticated_at_ = now;
        client_->refresh_mesh_peers();
    }
}

std::optional<PublicKey> NexusSession::last_world() const {
    return PublicKey::parse(memory_.world);
}

void NexusSession::remember_world(const PublicKey& server) {
    auto memory = memory_;
    memory.world = server.text();
    remember(std::move(memory));
}

void NexusSession::remember(NetworkMemory memory) {
    if (memory != memory_) {
        memory.write(device_.memory);
        memory_ = std::move(memory);
    }
}

}  // namespace vw::nexus
