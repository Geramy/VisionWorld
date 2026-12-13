#include <VWNexusNet/Neighbours/IntroductionLetter.hpp>

#include <VWNexusNet/Net/TunnelAddress.hpp>
#include <VWSchemas/neighbours/Introductions_generated.h>
#include <VWShared/Neighbours/Acquaintance.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <algorithm>
#include <cstdint>
#include <string_view>
#include <utility>

namespace vw::nexus {
namespace {

using Payload = packets::TablePayload<wire::IntroductionLetter>;
constexpr std::size_t kMaxTextBytes = 64;
constexpr std::size_t kMaxLocalEndpoints = 4;
constexpr std::chrono::seconds kLongest = net::Acquaintance::kLasts;

/// The server signs other things too, and none of them begins like this.
std::vector<std::uint8_t> statement(const ByteBuffer& letter) {
    constexpr std::string_view kPurpose = "vision-world/introductions/v1";
    std::vector<std::uint8_t> bytes{kPurpose.begin(), kPurpose.end()};
    const auto* begin = reinterpret_cast<const std::uint8_t*>(letter.data());
    bytes.insert(bytes.end(), begin, begin + letter.size());
    return bytes;
}

std::optional<IntroductionLetter::Device> device_from(const wire::IntroducedDevice& wire) {
    const auto& places = *wire.local_endpoints();
    if (wire.tunnel_key()->size() > kMaxTextBytes || wire.endpoint()->size() > kMaxTextBytes ||
        places.size() > kMaxLocalEndpoints) {
        return std::nullopt;
    }
    IntroductionLetter::Device device{.player = PlayerId{wire.player_id()}, .peer = {}};
    device.peer.mesh_pubkey = wire.tunnel_key()->str();
    device.peer.tunnel_ip = TunnelAddress{wire.tunnel_address()}.text();
    device.peer.endpoint = wire.endpoint()->str();
    for (const auto* place : places) {
        if (place->size() > kMaxTextBytes) {
            return std::nullopt;
        }
        device.peer.local_endpoints.push_back(place->str());
    }
    return device;
}

}  // namespace

packets::VWIntroductionsPacket IntroductionLetter::write(const lnsdk::Identity& server,
                                                         const DeviceKey& shown_to,
                                                         std::span<const Device> devices,
                                                         WallTime ends_at) {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<flatbuffers::Offset<wire::IntroducedDevice>> entries;
    for (const auto& [player, peer] : devices) {
        const auto address = TunnelAddress::parse(peer.tunnel_ip);
        if (!address) {
            continue;
        }
        const auto key = builder.CreateString(peer.mesh_pubkey);
        const auto endpoint = builder.CreateString(peer.endpoint);
        const auto places = builder.CreateVectorOfStrings(peer.local_endpoints);
        entries.push_back(
            wire::CreateIntroducedDevice(builder, static_cast<std::uint64_t>(player), key,
                                         address->number(), endpoint, places));
    }
    const auto shown = builder.CreateVector(shown_to.data(), shown_to.size());
    const auto all = builder.CreateVector(entries);
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
                             ends_at.time_since_epoch()).count();
    ByteBuffer letter;
    Payload::append(builder, wire::CreateIntroductionLetter(builder, shown, seconds, all), letter);

    packets::VWIntroductionsPacket::Signature signature;
    std::ranges::copy(server.sign(statement(letter)), signature.begin());
    return {std::move(letter), signature};
}

std::optional<std::vector<IntroductionLetter::Device>> IntroductionLetter::read(
    const packets::VWIntroductionsPacket& packet, const PublicKey& server, const DeviceKey& own,
    WallTime now) {
    if (!lnsdk::Identity::verify(server.bytes(), statement(packet.letter()), packet.signature())) {
        return std::nullopt;
    }
    const auto payload = Payload::parse(packet.letter());
    if (!payload) {
        return std::nullopt;
    }
    const auto& letter = payload->table();
    // In whole seconds, as a time that is far away does not fit into a WallTime.
    const auto ends_at = std::chrono::seconds{letter.ends_at()};
    const auto since_1970 =
        std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
    if (!std::ranges::equal(*letter.shown_to(), own) || ends_at <= since_1970 ||
        letter.devices()->size() > net::Neighbour::kMost) {
        return std::nullopt;
    }
    const auto left = std::min(ends_at - since_1970, kLongest);
    std::vector<Device> devices;
    for (const auto* entry : *letter.devices()) {
        auto device = device_from(*entry);
        if (!device) {
            return std::nullopt;
        }
        device->peer.ends_at = std::chrono::steady_clock::now() + left;
        devices.push_back(*std::move(device));
    }
    return devices;
}

}  // namespace vw::nexus
