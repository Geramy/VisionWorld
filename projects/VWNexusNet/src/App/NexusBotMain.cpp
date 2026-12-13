#include <VWBot/Crowd/Crowd.hpp>
#include <VWNexusNet/App/NexusBotOptions.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <cstdio>
#include <exception>
#include <span>

namespace {

using namespace vw::nexus;

/// Always the same for a name.
lnsdk::Identity person_of(const std::filesystem::path& data, const std::string& name) {
    const auto people = data / "people";
    std::filesystem::create_directories(people);
    return FileIdentity::load_or_create(people / (name + ".json"));
}

/// True when every bot was content. All of them share one device of the network.
bool play(const NexusBotOptions& options) {
    const auto identity = FileIdentity::load_or_create(options.data / "identity.json");
    WorldDoor door{options.network, options.desk,
                   {identity, "vision-world-bot", options.data / "network.json"}};
    const auto started_at = std::chrono::steady_clock::now();
    vw::bot::Crowd<NexusTransport> crowd{options.crowd, [&, is_first = true, number = 0U]() mutable {
        // The server remembers only how those look who say who they are.
        const auto look = options.crowd.look_of(number++);
        auto transport = look ? door.open(person_of(options.data, vw::bot::Showcase::name(*look))) : door.open();
        if (std::exchange(is_first, false)) {
            std::printf("In the world after %.2f s\n",
                        std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                                      started_at).count());
        }
        return transport;
    }};
    crowd.run();
    return crowd.report();
}

}  // namespace

/// Returns 0 when every bot was content, 1 when one was not, 2 when they could
/// not start.
int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const auto options = NexusBotOptions::from(
            {arguments,
             {"desk", "desk-key", "data", "count", "seconds", "behaviour", "nexus-domain",
              "nexus-region", "nexus-server", "nexus-port", "nexus-key", "nexus-ca"}});
        if (options.crowd.count == 0) {
            throw std::invalid_argument("--count must be at least 1");
        }
        return play(options) ? 0 : 1;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n%s\n", error.what(), NexusBotOptions::kUsage,
                     NetworkSettings::kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
