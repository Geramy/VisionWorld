#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Neighbours/VWIntroductionsPacket.hpp>

#include <LemonadeNexusSDK/Identity.hpp>
#include <LemonadeNexusSDK/IntroducedPeers.hpp>

#include <chrono>
#include <optional>
#include <span>
#include <vector>

namespace vw::nexus {

/// With it the server of a world tells one device about others that it may exchange packets
/// with directly. The server signs it with the key of its WorldProof, so nobody else in the
/// network can, and it is worth nothing to another device or after a few minutes.
class IntroductionLetter {
public:
    using WallTime = std::chrono::system_clock::time_point;

    struct Device {
        PlayerId player{};
        /// Its end time is that of the letter.
        lnsdk::IntroducedPeer peer;
    };

    [[nodiscard]] static packets::VWIntroductionsPacket write(const lnsdk::Identity& server,
                                                              const DeviceKey& shown_to,
                                                              std::span<const Device> devices,
                                                              WallTime ends_at);

    /// Nothing when it is not from `server`, not for `own` device, over, or names more or
    /// longer things than any server would.
    [[nodiscard]] static std::optional<std::vector<Device>> read(
        const packets::VWIntroductionsPacket& packet, const PublicKey& server,
        const DeviceKey& own, WallTime now);
};

}  // namespace vw::nexus
