#include <VWNexusNet/Net/NexusLog.hpp>

#include <spdlog/spdlog.h>

namespace vw::nexus {

void NexusLog::silence() {
    spdlog::set_level(spdlog::level::critical);
}

}  // namespace vw::nexus
