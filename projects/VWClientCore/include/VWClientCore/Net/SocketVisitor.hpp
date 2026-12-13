#pragma once

#include <VWShared/Core/PersonProof.hpp>
#include <VWShared/Net/SocketTransport.hpp>
#include <VWShared/Net/WrappedTransport.hpp>

#include <algorithm>
#include <optional>
#include <string_view>
#include <utility>

namespace vw::client {

/// A player's connection over plain sockets, which prove nobody's identity. For tests the
/// player can say who they are, without proof. Only vw_trusting_server believes that;
/// every other server ends the visit.
class SocketVisitor : public net::WrappedTransport<SocketVisitor, net::SocketTransport> {
public:
    static constexpr PeerId kServer = net::SocketTransport::kServer;

    /// With an empty `test_person` the player is a guest.
    SocketVisitor(net::SocketTransport connection, std::string_view test_person)
        : SocketVisitor(std::move(connection), claim_of(test_person)) {}
    /// For a server that takes something else than a name.
    SocketVisitor(net::SocketTransport connection, const std::optional<PersonProof>& claim)
        : WrappedTransport(std::move(connection)), claim_(claim) {}

    /// The same name is always the same person, and only its first 32 bytes count. The
    /// signature stays empty, so nobody can take this for a proof.
    [[nodiscard]] static std::optional<PersonProof> claim_of(std::string_view test_person) {
        if (test_person.empty()) {
            return std::nullopt;
        }
        PersonProof claim;
        auto& key = claim.person.bytes;
        std::ranges::copy(test_person.substr(0, key.size()), key.begin());
        return claim;
    }

private:
    friend class net::ITransport<SocketVisitor>;

    [[nodiscard]] std::optional<PersonProof> do_own_proof() const { return claim_; }

    std::optional<PersonProof> claim_;
};

}  // namespace vw::client
