#include <VWNexusNet/Net/NetworkMemory.hpp>

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>

namespace vw::nexus {
namespace {

constexpr const char* kServer = "server";
constexpr const char* kGenesisKey = "genesis_pubkey";
constexpr const char* kEpoch = "tier1_epoch";
constexpr const char* kChain = "tier1_chain";
constexpr const char* kHasJoined = "has_joined";
constexpr const char* kWorld = "world";
constexpr const char* kAnchor = "tier1_anchor";
constexpr const char* kSeal = "seal";

}  // namespace

NetworkMemory NetworkMemory::read(const std::filesystem::path& file) {
    std::ifstream input{file};
    const auto saved = nlohmann::json::parse(input, nullptr, false);
    try {
        return {saved.at(kServer).get<std::string>(), saved.at(kGenesisKey).get<std::string>(),
                saved.at(kEpoch).get<std::uint64_t>(), saved.at(kChain).get<std::string>(),
                saved.at(kHasJoined).get<bool>(), saved.value(kWorld, std::string{}),
                saved.value(kAnchor, std::string{}), saved.value(kSeal, std::string{})};
    } catch (const nlohmann::json::exception&) {
        return {};
    }
}

void NetworkMemory::write(const std::filesystem::path& file) const {
    const nlohmann::json saved{{kServer, server},
                               {kGenesisKey, genesis_key},
                               {kEpoch, epoch},
                               {kChain, chain},
                               {kHasJoined, has_joined},
                               {kWorld, world},
                               {kAnchor, anchor},
                               {kSeal, seal}};
    auto next = file;
    next += ".new";
    std::ofstream output{next};
    output << saved.dump(2) << '\n';
    output.close();
    std::error_code error;
    std::filesystem::rename(next, file, error);
    if (!output || error) {
        throw std::runtime_error("cannot write " + file.string());
    }
}

}  // namespace vw::nexus
