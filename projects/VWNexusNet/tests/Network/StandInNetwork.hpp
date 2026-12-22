#pragma once

#include "LateWrites.hpp"
#include "StandInTree.hpp"

#include <VWNexusNet/Net/NetworkSettings.hpp>

#include <LemonadeNexusSDK/BoringtunMesh.hpp>
#include <httplib.h>
#include <support/tier1_chain.hpp>

#include <condition_variable>
#include <filesystem>
#include <atomic>
#include <functional>
#include <mutex>
#include <set>
#include <string>
#include <thread>

namespace vw::nexus::test {

/// A Nexus network with one server, on this machine, for the real SDK to join.
/// It speaks the protocol and keeps the groups, but believes whoever asks, so it
/// says nothing about the security of the real one.
class StandInNetwork {
public:
    /// How often the list of its servers was made anew.
    static constexpr std::uint64_t kEpochs = 3;

    /// `directory` gets its certificate.
    explicit StandInNetwork(const std::filesystem::path& directory);
    ~StandInNetwork();

    StandInNetwork(const StandInNetwork&) = delete;
    StandInNetwork& operator=(const StandInNetwork&) = delete;

    [[nodiscard]] const NetworkSettings& settings() const { return settings_; }

    /// What devices have to sign at a login from now on. Nexus takes 32 bytes.
    void challenge_with(std::size_t bytes) { challenge_bytes_ = bytes; }
    [[nodiscard]] int count_signatures() const { return signatures_; }
    /// How often somebody asked for the list of its servers from the very beginning.
    [[nodiscard]] int count_walks() const { return walks_; }
    [[nodiscard]] LateWrites& late() { return late_; }
    /// Rejects `token` with HTTP 401 on private API calls until the device re-authenticates.
    void expire_token(std::string token);

private:
    using Json = nlohmann::json;
    /// Answers a device, or with nothing to refuse it.
    using Handler = std::function<std::optional<Json>(StandInTree::Device&, const Json& body,
                                                      const std::string& id)>;

    void add_public_routes();
    void add_private_routes();
    void add_tree_routes();
    [[nodiscard]] std::optional<Json> join(const Json& request);
    [[nodiscard]] Json prove(const std::string& nonce) const;
    /// Waits until the groups differ from what the device knows, as Nexus does.
    [[nodiscard]] Json peers(const std::string& id, const httplib::Request& request);
    [[nodiscard]] httplib::Server::Handler for_device(Handler handler, bool changes_groups);
    [[nodiscard]] bool is_expired(const httplib::Request& request) const;
    [[nodiscard]] static std::uint16_t start(httplib::SSLServer& server, std::jthread& thread);

    std::atomic<std::size_t> challenge_bytes_ = 32;
    std::atomic<int> signatures_ = 0;
    std::atomic<int> walks_ = 0;
    std::uint64_t next_token_ = 1;
    std::set<std::string> expired_tokens_;
    LateWrites late_;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::uint64_t revision_ = 1;
    bool is_stopping_ = false;
    StandInTree tree_;

    tier1_chain_test::Chain chain_;
    ::nexus::crypto::Ed25519Keypair identity_;
    std::pair<std::string, std::string> tunnel_keys_;
    lnsdk::BoringtunMesh tunnel_;
    std::filesystem::path certificate_;
    std::filesystem::path key_;
    NetworkSettings settings_;
    std::unique_ptr<httplib::SSLServer> public_;
    std::unique_ptr<httplib::SSLServer> private_;
    std::jthread public_thread_;
    std::jthread private_thread_;
};

}  // namespace vw::nexus::test
