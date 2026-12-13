#include "StandInNetwork.hpp"

#include <LemonadeNexusSDK/Identity.hpp>
#include <support/localhost_cert.hpp>

#include <chrono>
#include <stdexcept>
#include <utility>

namespace vw::nexus::test {
namespace {

constexpr const char* kHost = "localhost";
constexpr const char* kTunnelAddress = "10.64.0.1";
constexpr const char* kTunnelRange = "10.64.0.0/10";
constexpr std::uint16_t kPrivatePort = 9101;

void answer(httplib::Response& response, const nlohmann::json& body) {
    response.set_content(body.dump(), "application/json");
}

void refuse(httplib::Response& response) {
    response.status = httplib::StatusCode::Forbidden_403;
    answer(response, {{"success", false}, {"error", "insufficient permissions"}});
}

}  // namespace

StandInNetwork::StandInNetwork(const std::filesystem::path& directory)
    : identity_(tier1_chain_test::new_identity()),
      tunnel_keys_(lnsdk::BoringtunMesh::generate_keypair()),
      certificate_(directory / "network.crt"),
      key_(directory / "network.key") {
    std::vector members{identity_};
    while (members.size() < 5) {
        members.push_back(tier1_chain_test::new_identity());
    }
    chain_ = tier1_chain_test::Chain::make({members});
    if (!test_support::make_localhost_cert(certificate_, key_)) {
        throw std::runtime_error("cannot make a certificate");
    }
    lnsdk::BoringtunConfig tunnel;
    tunnel.private_key = tunnel_keys_.first;
    tunnel.public_key = tunnel_keys_.second;
    tunnel.tunnel_ip = std::string{kTunnelAddress} + "/32";
    tunnel.allowed_ips = {kTunnelRange};
    if (!tunnel_.start(tunnel)) {
        throw std::runtime_error("cannot open the tunnel");
    }
    private_ = std::make_unique<httplib::SSLServer>(certificate_.c_str(), key_.c_str());
    public_ = std::make_unique<httplib::SSLServer>(certificate_.c_str(), key_.c_str());
    for (auto* server : {private_.get(), public_.get()}) {
        server->new_task_queue = [] { return new httplib::ThreadPool(64); };
    }
    add_private_routes();
    const auto private_port = start(*private_, private_thread_);
    tunnel_.tcp_ingress(kPrivatePort, "tcp:127.0.0.1:" + std::to_string(private_port));
    add_public_routes();
    settings_.server = kHost;
    settings_.port = start(*public_, public_thread_);
    settings_.genesis_key = ::nexus::crypto::to_base64(chain_.genesis.public_key);
    settings_.ca_file = certificate_;
}

StandInNetwork::~StandInNetwork() {
    {
        const std::scoped_lock lock{mutex_};
        is_stopping_ = true;
    }
    changed_.notify_all();
    public_->stop();
    private_->stop();
}

std::uint16_t StandInNetwork::start(httplib::SSLServer& server, std::jthread& thread) {
    const auto port = server.bind_to_any_port("127.0.0.1");
    thread = std::jthread{[&server] { server.listen_after_bind(); }};
    server.wait_until_ready();
    return static_cast<std::uint16_t>(port);
}

void StandInNetwork::add_public_routes() {
    public_->Get("/api/health", [](const auto&, auto& response) {
        answer(response, {{"status", "ok"}});
    });
    public_->Get("/api/servers", [](const auto&, auto& response) {
        answer(response, Json::array());
    });
    public_->Get("/api/tier1/authority", [this](const auto& request, auto& response) {
        const auto page = chain_.page_after(std::stoull(request.get_param_value("have_epoch")), 1);
        if (!page) {
            response.status = httplib::StatusCode::NotFound_404;
            return;
        }
        const auto bytes = ::nexus::security::encode_authority_chain_page(*page);
        answer(response, {{"page", ::nexus::crypto::to_base64(bytes)}});
    });
    public_->Get("/api/tier1/proof", [this](const auto& request, auto& response) {
        answer(response, prove(request.get_param_value("nonce")));
    });
    public_->Post("/api/auth/challenge", [this](const auto&, auto& response) {
        answer(response, {{"challenge", lnsdk::Identity::to_base64(std::vector<std::uint8_t>(challenge_bytes_))}});
    });
    public_->Post("/api/auth", [this](const auto& request, auto& response) {
        signatures_ += Json::parse(request.body).contains("signature") ? 1 : 0;
        answer(response, {{"authenticated", true}, {"user_id", "x"}, {"session_token", "new"}});
    });
    public_->Post("/api/join", [this](const auto& request, auto& response) {
        auto body = Json::parse(request.body);
        signatures_ += body.contains("signature") ? 1 : 0;
        if (late_.holds(body, response)) {
            return;
        }
        if (const auto joined = join(body)) {
            answer(response, *joined);
        } else {
            refuse(response);
        }
    });
}

StandInNetwork::Json StandInNetwork::prove(const std::string& nonce) const {
    const auto proof = ::nexus::security::sign_tier1_endpoint_proof(
        chain_.network, ::nexus::security::EpochId{1}, kHost, settings_.port,
        ::nexus::crypto::from_hex(nonce), identity_);
    return {{"node_id", ::nexus::crypto::to_base64(proof.node.bytes)},
            {"epoch", 1},
            {"host", proof.host},
            {"port", proof.port},
            {"signature", ::nexus::crypto::to_base64(proof.signature)}};
}

std::optional<StandInNetwork::Json> StandInNetwork::join(const Json& request) {
    const std::scoped_lock lock{mutex_};
    const auto* const device = tree_.join(
        request.at("public_key"), request.at("mesh_pubkey"),
        request.value("hostname", std::string{}), request.value("link_token", std::string{}));
    if (device == nullptr) {
        return std::nullopt;
    }
    ++revision_;
    changed_.notify_all();
    std::vector<lnsdk::MeshPeer> peers;
    for (const auto& known : tree_.devices()) {
        lnsdk::MeshPeer peer;
        peer.mesh_pubkey = known.tunnel_key;
        peer.tunnel_ip = known.tunnel_ip + "/32";
        peers.push_back(peer);
    }
    static_cast<void>(tunnel_.sync_peers(peers));
    return Json{
            {"token", device->id},
            {"node_id", device->id},
            {"tunnel_ip", device->tunnel_ip + "/32"},
            {"server_tunnel_ip", kTunnelAddress},
            {"server_private_fqdn", kHost},
            {"private_api_port", kPrivatePort},
            {"mesh_server_pubkey", tunnel_keys_.second},
            {"mesh_endpoint", "127.0.0.1:" + std::to_string(tunnel_.bound_port())},
            {"tunnel_subnet", kTunnelRange}};
}

httplib::Server::Handler StandInNetwork::for_device(Handler handler, bool changes_groups) {
    return [this, changes_groups, handler = std::move(handler)](const auto& request,
                                                                auto& response) {
        constexpr std::string_view kBearer = "Bearer ";
        const auto authorization = request.get_header_value("Authorization");
        const std::scoped_lock lock{mutex_};
        auto* const device = authorization.starts_with(kBearer)
                                 ? tree_.find(authorization.substr(kBearer.size()))
                                 : nullptr;
        const auto id = request.matches.size() > 1 ? request.matches[1].str() : std::string{};
        const auto body = request.body.empty() ? Json::object() : Json::parse(request.body);
        const auto reply = device == nullptr ? std::nullopt : handler(*device, body, id);
        if (!reply) {
            refuse(response);
            return;
        }
        if (changes_groups) {
            ++revision_;
            changed_.notify_all();
        }
        answer(response, *reply);
    };
}

void StandInNetwork::add_private_routes() {
    using Device = StandInTree::Device;
    private_->Get("/api/mesh/peers/(.+)", [this](const auto& request, auto& response) {
        answer(response, peers(request.matches[1], request));
    });
    private_->Post("/api/mesh/heartbeat", for_device([this](Device& device, const Json& body, auto&) {
        device.local_endpoints = body.value("local_endpoints", Json::array());
        if (!device.local_endpoints.empty()) {
            const auto seen = device.local_endpoints.front().get<std::string>();
            const auto endpoint = "127.0.0.1" + seen.substr(seen.rfind(':'));
            revision_ += endpoint == device.endpoint ? 0 : 1;
            device.endpoint = endpoint;
            changed_.notify_all();
        }
        const auto revision = std::to_string(revision_);
        return std::optional<Json>{{{"success", true}, {"peers_revision", revision},
                                    {"devices_revision", revision}}};
    }, false));
    private_->Get("/api/tree/memberships", for_device([this](Device& device, auto&, auto&) {
        return std::optional{tree_.memberships_of(device)};
    }, false));
    private_->Get("/api/tree/devices/(.+)", for_device([this](Device& device, auto&, auto& id) {
        return std::optional{tree_.devices_in(id, device)};
    }, false));
    private_->Get("/api/tree/node/(.+)", for_device([this](Device&, auto&, auto& id) {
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

StandInNetwork::Json StandInNetwork::peers(const std::string& id,
                                           const httplib::Request& request) {
    std::unique_lock lock{mutex_};
    if (request.has_param("wait_revision")) {
        const auto known = request.get_param_value("wait_revision");
        const auto timeout = request.get_param_value("timeout");
        changed_.wait_for(lock, std::chrono::seconds{timeout.empty() ? 25 : std::stoi(timeout)},
                          [&] { return is_stopping_ || std::to_string(revision_) != known; });
    }
    const auto* const device = tree_.find(id);
    return {{"peers", device == nullptr ? Json::array() : tree_.peers_of(*device)},
            {"peers_revision", std::to_string(revision_)}};
}

}  // namespace vw::nexus::test
