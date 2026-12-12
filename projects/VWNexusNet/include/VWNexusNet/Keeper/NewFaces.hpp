#pragma once

#include <LemonadeNexusSDK/Types.hpp>

#include <set>
#include <string>
#include <utility>
#include <vector>

namespace vw::nexus {

/// Notices who is new among the devices that the tunnel can reach. The list is at hand
/// and changes soon after the network does, so it can be looked at often.
class NewFaces {
public:
    /// True when there is a device that was not there the last time.
    [[nodiscard]] bool in(const std::vector<lnsdk::MeshPeer>& devices) {
        std::set<std::string> here;
        auto is_one_new = false;
        for (const auto& device : devices) {
            is_one_new = !here_.contains(device.node_id) || is_one_new;
            here.insert(device.node_id);
        }
        here_ = std::move(here);
        return is_one_new;
    }

private:
    std::set<std::string> here_;
};

}  // namespace vw::nexus
