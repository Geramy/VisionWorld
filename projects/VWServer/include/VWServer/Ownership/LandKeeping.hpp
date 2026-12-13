#pragma once

#include <VWInventory/Storage/MemoryInventoryStore.hpp>
#include <VWLand/Mail/MemoryMailStore.hpp>
#include <VWLand/Storage/MemoryLandStore.hpp>
#include <VWServer/World/WorldStores.hpp>
#ifdef VW_HAS_DATABASE
#include <VWStorage/Inventory/PostgresInventoryStore.hpp>
#include <VWStorage/Land/PostgresLandStore.hpp>
#include <VWStorage/Mail/PostgresMailStore.hpp>
#endif

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

namespace vw::server {

/// Chooses what keeps the land, the messages that wait and what people have when a server
/// stops.
struct LandKeeping {
    /// Calls `serve` with WorldStores: the database that VW_DATABASE_FILE or VW_DATABASE
    /// names, or else memory. Prints which. Throws std::runtime_error for a database that
    /// is named but cannot be used, rather than let people build on sand.
    template <typename Serve>
    static void with_store(Serve&& serve) {
#ifdef VW_HAS_DATABASE
        if (const auto address = storage::DatabaseAddress::from_environment()) {
            say("Land, messages and inventories are kept in the database");
            serve(WorldStores{std::make_shared<storage::PostgresLandStore>(*address, report),
                              std::make_shared<storage::PostgresMailStore>(*address, report),
                              std::make_shared<storage::PostgresInventoryStore>(*address, report)});
            return;
        }
#else
        if (std::getenv("VW_DATABASE_FILE") != nullptr || std::getenv("VW_DATABASE") != nullptr) {
            throw std::runtime_error{"This server was built without libpq, so it has no database"};
        }
#endif
        say("NO DATABASE: land, messages and inventories are kept in memory, and are gone when "
            "this server stops. Set VW_DATABASE_FILE to keep them");
        serve(WorldStores{std::make_shared<land::MemoryLandStore>(),
                          std::make_shared<land::MemoryMailStore>(),
                          std::make_shared<inventory::MemoryInventoryStore>()});
    }

private:
    static void say(const char* text) {
        std::puts(text);
        std::fflush(stdout);
    }

    static void report(const std::string& problem) {
        say(problem.empty() ? "The database answers again" : ("Database: " + problem).c_str());
    }
};

}  // namespace vw::server
