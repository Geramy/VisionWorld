#include <VWNexusNet/Keeper/KeeperRequest.hpp>

#include <algorithm>

namespace vw::nexus {

std::optional<KeeperRequest> KeeperRequest::parse(const Bytes& bytes) {
    const auto wish = static_cast<Wish>(bytes.front());
    if (wish < Wish::PlayerCode || wish > Wish::SpareCertificate) {
        return std::nullopt;
    }
    KeeperRequest request{wish};
    std::copy(bytes.begin() + 1, bytes.end(), request.key.begin());
    return request;
}

KeeperRequest::Bytes KeeperRequest::bytes() const {
    Bytes bytes{static_cast<std::uint8_t>(wish)};
    std::ranges::copy(key, bytes.begin() + 1);
    return bytes;
}

}  // namespace vw::nexus
