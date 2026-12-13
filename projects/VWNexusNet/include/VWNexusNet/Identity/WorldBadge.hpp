#pragma once

#include <VWNexusNet/Neighbours/IntroductionLetter.hpp>
#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/WorldProof.hpp>
#include <VWShared/Neighbours/Acquaintance.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <chrono>
#include <mutex>
#include <span>
#include <string>
#include <utility>

namespace vw::nexus {

/// What a world server shows to apps. For any thread, as the certificate changes while
/// the server runs.
class WorldBadge {
public:
    WorldBadge(const lnsdk::Identity& server, std::string certificate)
        : server_(server), certificate_(std::move(certificate)) {}

    void renew(std::string certificate) {
        const std::scoped_lock lock{mutex_};
        certificate_ = std::move(certificate);
    }

    /// Lets a device talk to others directly for as long as net::Acquaintance says.
    [[nodiscard]] packets::VWIntroductionsPacket introduce(
        const DeviceKey& to, std::span<const IntroductionLetter::Device> devices) const {
        return IntroductionLetter::write(
            server_, to, devices, std::chrono::system_clock::now() + net::Acquaintance::kLasts);
    }

    /// The answer for the device that asks.
    [[nodiscard]] WorldProof show(const WorldQuestion& question, const DeviceKey& asking) const;

private:
    const lnsdk::Identity server_;
    mutable std::mutex mutex_;
    std::string certificate_;
};

}  // namespace vw::nexus
