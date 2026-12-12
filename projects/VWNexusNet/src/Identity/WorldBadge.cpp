#include <VWNexusNet/Identity/WorldBadge.hpp>

#include <VWNexusNet/Identity/WorldSignature.hpp>

namespace vw::nexus {

WorldProof WorldBadge::show(const WorldQuestion& question, const DeviceKey& asking) const {
    std::unique_lock lock{mutex_};
    auto certificate = certificate_;
    lock.unlock();
    return WorldSignature::make(server_, std::move(certificate), question, asking);
}

}  // namespace vw::nexus
