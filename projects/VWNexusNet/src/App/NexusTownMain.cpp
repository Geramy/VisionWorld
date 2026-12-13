#include <VWBot/Town/TownErrand.hpp>
#include <VWNexusNet/Desk/DeskSettings.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <cstdio>
#include <exception>
#include <filesystem>
#include <span>
#include <stdexcept>

/// Builds the town in a world of the Nexus network, or takes it away. The folder of `--data` holds
/// the person who owns it: only with the same folder it can be changed or taken away later.
int main(int argc, char** argv) {
    using namespace vw::nexus;
    using Errand = vw::bot::TownErrand<NexusTransport>;
    try {
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const vw::CommandLine line{arguments,
                                   {"do", "desk", "desk-key", "data", "nexus-domain", "nexus-region", "nexus-server",
                                    "nexus-port", "nexus-key", "nexus-ca"}};
        const Errand errand{line};
        const std::filesystem::path data{line.text("data", "")};
        if (data.empty()) {
            throw std::invalid_argument("--data must name a folder that is kept");
        }
        std::filesystem::create_directories(data);
        WorldDoor door{NetworkSettings::from(line),
                       DeskSettings::from(line.text("desk", ""), line.text("desk-key", "")),
                       {FileIdentity::load_or_create(data / "identity.json"), "vision-world-town", data / "network.json"}};
        auto transport = door.open(FileIdentity::load_or_create(data / "builder.json"));
        return errand.run(transport);
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: vw_town_nexus %s --data FOLDER --desk host[:8443] --desk-key key\n%s\n",
                     error.what(), Errand::kUsage, NetworkSettings::kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
