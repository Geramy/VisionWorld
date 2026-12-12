#pragma once

#include <VWShared/Net/WrappedTransport.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <utility>

namespace vw::bot {

/// Only for tests: believes everyone who says who they are, which a real transport must
/// never do. A headset of the same number goes with each person.
template <typename Inner>
class TrustingTransport : public net::WrappedTransport<TrustingTransport<Inner>, Inner> {
public:
    explicit TrustingTransport(Inner inner, std::uint8_t own_person = 0)
        : net::WrappedTransport<TrustingTransport, Inner>(std::move(inner)),
          own_person_(own_person) {}

private:
    friend class net::ITransport<TrustingTransport>;

    std::optional<DeviceKey> do_device_of(PeerId peer) {
        const auto found = devices_.find(peer);
        return found == devices_.end() ? std::nullopt : std::optional{found->second};
    }
    std::optional<PersonProof> do_own_proof() {
        return own_person_ == 0 ? std::nullopt
                                : std::optional{PersonProof{PersonKey{{own_person_}}, {}}};
    }
    bool do_vouches_for(PeerId peer, const PersonProof& proof) {
        devices_[peer] = proof.person.bytes;
        return true;
    }

    std::uint8_t own_person_;
    std::map<PeerId, DeviceKey> devices_;
};

}  // namespace vw::bot
