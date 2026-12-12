#pragma once

#include <VWLand/Storage/ILandStore.hpp>
#include <VWStorage/Land/RowVersions.hpp>
#include <VWStorage/Postgres/Connection.hpp>

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace vw::storage {

/// Keeps land in PostgreSQL. Several servers can share the database: each has its own
/// number, and of two that change the same city, group or person only one succeeds.
/// Belongs to one thread at a time, and connects by itself when it must.
class PostgresLandStore : public land::ILandStore<PostgresLandStore> {
public:
    using Report = std::function<void(const std::string& problem)>;

    /// `report` hears of each new problem once, and an empty text when it is over.
    explicit PostgresLandStore(DatabaseAddress address, Report report = {})
        : address_(std::move(address)), report_(std::move(report)) {}

private:
    friend class land::ILandStore<PostgresLandStore>;

    /// What the row of this server says. It changes with every change that is kept, so
    /// it tells whether one was kept when the answer got lost.
    struct Seat {
        std::uint16_t server = 0;
        std::int64_t epoch = 0;
        std::int64_t last_change = 0;
        std::uint64_t last_id = 0;
    };

    /// The first time, this ends what an older server with the same number could do.
    [[nodiscard]] std::optional<land::LandChanges> do_load(std::uint16_t server);
    [[nodiscard]] land::Saving do_save(const land::LandChanges& changes);

    [[nodiscard]] Connection& connection();
    void take_seat(std::uint16_t server);
    [[nodiscard]] land::Saving write(const land::LandChanges& changes);
    /// When our own row is not as we left it.
    [[nodiscard]] land::Saving explain_lost_seat();
    void log(const land::LandChanges& changes);
    void kept();
    void note(const std::string& problem);

    DatabaseAddress address_;
    Report report_;
    std::string last_problem_;
    std::optional<Connection> connection_;
    std::optional<Seat> seat_;
    RowVersions versions_;
    /// Set while nobody knows whether the last change was kept.
    bool is_uncertain_ = false;
};

}  // namespace vw::storage
