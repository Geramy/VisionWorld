#pragma once

#include <VWNexusNet/Desk/DeskServer.hpp>
#include <VWNexusNet/Desk/DeskSettings.hpp>

#include <VWShared/Core/CommandLine.hpp>

#include <cstdint>
#include <filesystem>
#include <stdexcept>

namespace vw::nexus {

/// How to start the desk.
struct DeskOptions {
    static constexpr const char* kUsage =
        "vw_desk --data directory for its key --keeper socket of vw_keeper\n"
        "       [--listen 0.0.0.0] [--port 8443]";

    [[nodiscard]] static DeskOptions from(const CommandLine& line) {
        DeskOptions options{line.text("data", ""),
                            line.text("keeper", ""),
                            {line.text("listen", "0.0.0.0"),
                             line.number<std::uint16_t>("port", DeskSettings::kUsualPort)}};
        if (options.data.empty() || options.keeper.empty()) {
            throw std::invalid_argument("--data and --keeper are needed");
        }
        return options;
    }

    std::filesystem::path data;
    std::filesystem::path keeper;
    DeskServer::Door door;
};

}  // namespace vw::nexus
