#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::nexus {

/// What another program on this machine asks the keeper of the group for. It always
/// has the same size, so there is nothing to go wrong in reading it. The answer is
/// text or DER until the keeper closes, and empty for no.
struct KeeperRequest {
    enum class Wish : std::uint8_t {
        /// A code that makes a player a member of the group.
        PlayerCode = 1,
        /// An invite that places the world server with `key` in the group.
        WorldPlace = 2,
        /// A certificate for `key`, which the desk shows to apps.
        DeskCertificate = 3,
        /// A certificate for `key` of a world server in the group.
        WorldCertificate = 4,
        /// An invite that places the helper with `key` among the world servers.
        HelperPlace = 5,
        /// An invite that places the spare keeper with `key` among the keepers.
        SparePlace = 6,
        /// A certificate for `key` of a spare keeper, which can sign for others with it.
        SpareCertificate = 7
    };

    static constexpr std::size_t kBytes = 1 + std::tuple_size_v<PublicKey::Bytes>;
    static constexpr std::size_t kMaxAnswerBytes = 4096;
    using Bytes = std::array<std::uint8_t, kBytes>;

    [[nodiscard]] static std::optional<KeeperRequest> parse(const Bytes& bytes);
    [[nodiscard]] Bytes bytes() const;

    Wish wish;
    PublicKey::Bytes key{};
};

}  // namespace vw::nexus
