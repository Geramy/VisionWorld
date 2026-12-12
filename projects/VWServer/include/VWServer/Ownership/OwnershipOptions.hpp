#pragma once

#include <VWServer/Ownership/OwnershipRules.hpp>
#include <VWShared/Core/CommandLine.hpp>

namespace vw::server {

/// The part of a server's command line that is about owning land.
struct OwnershipOptions {
    static constexpr const char* kPerPerson = "free-cities-per-person";
    static constexpr const char* kPerDevice = "free-cities-per-device";
    static constexpr const char* kPerHour = "free-cities-per-hour";
    static constexpr const char* kServer = "server-number";

    static constexpr const char* kUsage =
        "       [--free-cities-per-person 1] [--free-cities-per-device 1]\n"
        "       [--free-cities-per-hour 10]  in the whole world. 0 means any number\n"
        "       [--server-number 1]  differs for each server with the same database";

    [[nodiscard]] static OwnershipRules from(const CommandLine& line) {
        OwnershipRules rules;
        auto& free = rules.free_cities;
        free.per_person = line.number(kPerPerson, free.per_person);
        free.per_device = line.number(kPerDevice, free.per_device);
        free.per_hour = line.number(kPerHour, free.per_hour);
        rules.server = line.number(kServer, rules.server);
        return rules;
    }
};

}  // namespace vw::server
