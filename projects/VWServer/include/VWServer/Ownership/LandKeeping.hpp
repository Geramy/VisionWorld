#pragma once

#ifdef VW_HAS_BUCKET
#include <VWBucket/Http/HttpBucket.hpp>
#include <VWFiles/Bucket/BucketShelf.hpp>
#endif
#include <VWFiles/Shelf/DiskShelf.hpp>
#include <VWFiles/Shelf/MemoryShelf.hpp>
#include <VWInventory/Storage/MemoryInventoryStore.hpp>
#include <VWLand/Mail/MemoryMailStore.hpp>
#include <VWLand/Storage/MemoryLandStore.hpp>
#include <VWServer/World/WorldStores.hpp>
#ifdef VW_HAS_DATABASE
#include <VWStorage/Inventory/PostgresInventoryStore.hpp>
#include <VWStorage/Land/PostgresLandStore.hpp>
#include <VWStorage/Mail/PostgresMailStore.hpp>
#endif

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace vw::server {

/// Chooses what keeps the land, the messages that wait and what people have when a server
/// stops.
struct LandKeeping {
    /// Calls `serve` with WorldStores: the database that VW_DATABASE_FILE or VW_DATABASE
    /// names, or else memory. Prints which. Throws std::runtime_error for a database that
    /// is named but cannot be used, rather than let people build on sand. VW_FILES_DIRECTORY
    /// names the folder for what people import, VW_FILES_GB how much may be in it if not
    /// everything, and VW_FILES_KEEP_FREE_GB how much of the disk they leave to all else.
    template <typename Serve>
    static void with_store(Serve&& serve) {
        if (const auto* folder = std::getenv("VW_FILES_DIRECTORY")) {
            say(("Files are kept in " + std::string{folder}).c_str());
            constexpr auto kNoEnd = std::numeric_limits<std::uint64_t>::max();
            const auto room = gigabytes("VW_FILES_GB").value_or(kNoEnd);
            const auto free = gigabytes("VW_FILES_KEEP_FREE_GB").value_or(kUsualFreeBytes);
            with_bucket(std::make_unique<files::DiskShelf>(folder, room, free), serve);
        } else {
            say("Files that people import are kept in memory. Set VW_FILES_DIRECTORY to keep them");
            with_files(std::make_shared<files::MemoryShelf>(), serve);
        }
    }

private:
    /// The database and its copies may lie on the same disk, and nothing works without them.
    static constexpr std::uint64_t kUsualFreeBytes = std::uint64_t{15} << 30U;

    [[nodiscard]] static std::optional<std::uint64_t> gigabytes(const char* setting) {
        const auto* number = std::getenv(setting);
        return number != nullptr ? std::optional{std::uint64_t{std::stoull(number)} << 30U} : std::nullopt;
    }

    /// Puts the bucket that VW_BUCKET_FILE names behind the disk.
    template <typename Serve>
    static void with_bucket(std::unique_ptr<files::DiskShelf> disk, Serve&& serve) {
#ifdef VW_HAS_BUCKET
        if (const auto settings = bucket::BucketSettings::from_environment()) {
            say("Files go on to the bucket, and the disk keeps copies");
            with_files(std::make_shared<files::BucketShelf<bucket::HttpBucket>>(
                           std::make_shared<bucket::HttpBucket>(*settings), std::move(disk),
                           [](const std::string& news) { say(news.c_str()); }),
                       serve);
            return;
        }
#else
        if (std::getenv("VW_BUCKET_FILE") != nullptr) {
            throw std::runtime_error{"This server was built without the Nexus SDK, so it has no bucket"};
        }
#endif
        with_files(std::shared_ptr{std::move(disk)}, serve);
    }

    template <typename Files, typename Serve>
    static void with_files(std::shared_ptr<Files> files, Serve&& serve) {
#ifdef VW_HAS_DATABASE
        if (const auto address = storage::DatabaseAddress::from_environment()) {
            say("Land, messages and inventories are kept in the database");
            serve(WorldStores{std::make_shared<storage::PostgresLandStore>(*address, report),
                              std::make_shared<storage::PostgresMailStore>(*address, report),
                              std::make_shared<storage::PostgresInventoryStore>(*address, report),
                              std::move(files)});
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
                          std::make_shared<inventory::MemoryInventoryStore>(), std::move(files)});
    }

    static void say(const char* text) {
        std::puts(text);
        std::fflush(stdout);
    }

    static void report(const std::string& problem) {
        say(problem.empty() ? "The database answers again" : ("Database: " + problem).c_str());
    }
};

}  // namespace vw::server
