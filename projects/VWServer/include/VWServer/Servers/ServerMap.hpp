#pragma once

#include <VWServer/Servers/ServerArea.hpp>

#include <cstdint>
#include <utility>
#include <vector>

namespace vw::server {

/// Says which server runs which land. Every place has exactly one.
class ServerMap {
public:
    /// Runs all land that is in no area.
    static constexpr std::uint16_t kMain = 0;

    ServerMap() = default;
    /// Where areas overlap, the first one counts.
    explicit ServerMap(std::vector<ServerArea> areas) : areas_(std::move(areas)) {}

    [[nodiscard]] std::uint16_t server_of(const wire::WorldPosition& place) const;

private:
    std::vector<ServerArea> areas_;
};

}  // namespace vw::server
