#pragma once

#include <httplib.h>
#include <nlohmann/json.hpp>

#include <chrono>
#include <map>
#include <mutex>
#include <string>

namespace vw::nexus::test {

/// Lets joins wait, as Nexus does while its voters write nothing. The first wish of a
/// device counts, and is done once the time is over.
class LateWrites {
public:
    void hold_for(std::chrono::seconds time) {
        const std::scoped_lock lock{mutex_};
        until_ = std::chrono::steady_clock::now() + time;
    }

    /// True when the join has to wait, and the device then has its answer.
    [[nodiscard]] bool holds(nlohmann::json& join, httplib::Response& response) {
        const std::scoped_lock lock{mutex_};
        const std::string device = join.at("public_key");
        if (std::chrono::steady_clock::now() >= until_) {
            if (const auto first = waiting_.extract(device)) {
                join["link_token"] = first.mapped();
            }
            return false;
        }
        waiting_.try_emplace(device, join.value("link_token", std::string{}));
        response.status = httplib::StatusCode::Accepted_202;
        response.set_content(R"({"success":true,"status":"pending"})", "application/json");
        return true;
    }

private:
    std::mutex mutex_;
    std::chrono::steady_clock::time_point until_;
    std::map<std::string, std::string> waiting_;
};

}  // namespace vw::nexus::test
