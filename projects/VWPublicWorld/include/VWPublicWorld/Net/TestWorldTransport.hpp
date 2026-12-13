#pragma once

#include <VWPublicWorld/Person/TestPerson.hpp>
#include <VWShared/Net/WrappedTransport.hpp>

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::publicworld {

/// For the server of the public test world, where a TestPerson says who someone is. Plain
/// sockets know no devices, so each person counts as a headset of their own.
template <typename Inner>
class TestWorldTransport : public net::WrappedTransport<TestWorldTransport<Inner>, Inner> {
    using Base = net::WrappedTransport<TestWorldTransport, Inner>;

public:
    /// `own_host` is the address of this machine. Its bots may be as many as they like.
    TestWorldTransport(Inner inner, std::string own_host)
        : Base(std::move(inner)), own_host_(std::move(own_host)) {}

private:
    friend class net::ITransport<TestWorldTransport>;

    std::string do_origin_of(PeerId peer) {
        auto origin = Base::do_origin_of(peer);
        return origin == own_host_ ? std::string{} : origin;
    }
    std::optional<DeviceKey> do_device_of(PeerId peer) {
        const auto found = devices_.find(peer);
        return found == devices_.end() ? std::nullopt : std::optional{found->second};
    }
    static std::optional<PersonProof> do_own_proof() { return std::nullopt; }
    bool do_vouches_for(PeerId peer, const PersonProof& proof) {
        if (!TestPerson::is_good(proof)) {
            return false;
        }
        devices_[peer] = proof.person.bytes;
        return true;
    }
    void do_drop(PeerId peer) {
        devices_.erase(peer);
        Base::do_drop(peer);
    }
    std::vector<PeerId> do_take_departed() {
        auto departed = Base::do_take_departed();
        for (const auto peer : departed) {
            devices_.erase(peer);
        }
        return departed;
    }

    std::string own_host_;
    std::map<PeerId, DeviceKey> devices_;
};

}  // namespace vw::publicworld
