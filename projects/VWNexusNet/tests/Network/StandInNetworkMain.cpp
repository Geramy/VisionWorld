#include "StandInNetwork.hpp"

#include <VWNexusNet/Net/NexusLog.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <cstdio>
#include <thread>

/// Runs a stand-in network until it is stopped, and prints the options that make
/// a program join it. Its certificate goes into the directory given.
int main(int argc, char** argv) {
    if (argc != 2) {
        return 2;
    }
    vw::StopSignal::listen();
    vw::nexus::NexusLog::silence();
    const vw::nexus::test::StandInNetwork network{argv[1]};
    const auto& settings = network.settings();
    std::printf("--nexus-server %s --nexus-port %u --nexus-key %s --nexus-ca %s\n",
                settings.server.c_str(), settings.port, settings.genesis_key.c_str(),
                settings.ca_file.c_str());
    std::fflush(stdout);
    while (!vw::StopSignal::received()) {
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }
}
