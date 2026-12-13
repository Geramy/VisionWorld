#pragma once

#include "StandInNetwork.hpp"

#include <VWNexusNet/Keeper/GroupKeeper.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <list>
#include <string>
#include <thread>
#include <utility>

namespace vw::nexus::test {

/// A network with the keeper of the group and a world server in it, and whoever the
/// test lets join. Each has an identity of its own and a real SDK client.
class TestWorld : public ::testing::Test {
protected:
    /// Longer than 30 s: the SDK can miss who comes at the moment that a device opens
    /// its tunnel, and looks at the whole list again only after that time.
    static constexpr std::chrono::seconds kTimeout{45};

    struct Device {
        Device(const NetworkSettings& network, const NexusSession::Device& device)
            : identity(device.identity), session(network, device) {}

        [[nodiscard]] PublicKey key() const { return PublicKey{identity.public_key()}; }
        [[nodiscard]] lnsdk::LemonadeNexusClient& client() { return *session.join(); }

        lnsdk::Identity identity;
        NexusSession session;
    };

    ~TestWorld() override { std::filesystem::remove_all(directory_); }

    Device& join_as(const std::string& name, std::function<std::string()> invite = {},
                    bool is_for_members = false) {
        const auto identity = somebody();
        const NexusSession::Device device{.identity = identity,
                                          .name = name,
                                          .memory = directory_ / (name + ".json"),
                                          .invite = std::move(invite),
                                          .is_for_members = is_for_members};
        return devices_.emplace_back(network_.settings(), device);
    }

    template <typename Condition>
    static bool eventually(Condition&& condition) {
        const auto deadline = std::chrono::steady_clock::now() + kTimeout;
        while (!condition()) {
            if (std::chrono::steady_clock::now() > deadline) {
                return false;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
        }
        return true;
    }

    [[nodiscard]] GroupKeeper::Options options_with(std::size_t worlds) const {
        return {directory_ / "bans.txt", directory_ / "worlds.txt", directory_ / "group.txt",
                worlds};
    }

    static lnsdk::Identity somebody() {
        lnsdk::Identity identity;
        identity.generate();
        return identity;
    }

    std::filesystem::path directory_ =
        std::filesystem::path{::testing::TempDir()} /
        ::testing::UnitTest::GetInstance()->current_test_info()->name();
    StandInNetwork network_{(std::filesystem::create_directories(directory_), directory_)};
    std::list<Device> devices_;
    Device& owner_ = join_as("keeper", {}, true);
    GroupKeeper keeper_{owner_.session.join(), owner_.identity, options_with(1)};
    Device& world_ = join_as(
        "world", [this] { return keeper_.answer({KeeperRequest::Wish::WorldPlace, world_.key().bytes()}); },
        true);
};

}  // namespace vw::nexus::test
