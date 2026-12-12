#include <VWStorage/Land/PostgresLandStore.hpp>

#include <VWStorage/Land/LandLoader.hpp>
#include <VWStorage/Land/LandWriter.hpp>
#include <VWStorage/Land/PeopleLoader.hpp>
#include <VWStorage/Land/PeopleWriter.hpp>
#include <VWStorage/Postgres/Transaction.hpp>
#include <VWStorage/Schema/SchemaUpdate.hpp>

#include <vector>

namespace vw::storage {

using land::Saving;

std::optional<land::LandChanges> PostgresLandStore::do_load(std::uint16_t server) {
    try {
        if (!seat_ || seat_->server != server) {
            take_seat(server);
        }
        auto& open = connection();
        Transaction transaction{open, "BEGIN ISOLATION LEVEL REPEATABLE READ READ ONLY"};
        open.run("SELECT set_config('statement_timeout', '60s', true)");
        versions_ = {};
        land::LandChanges all;
        all.last_id = seat_->last_id;
        PeopleLoader{open, versions_}.load(all.people);
        LandLoader{open, versions_}.load(all);
        transaction.commit();
        note({});
        return all;
    } catch (const DatabaseError& error) {
        connection_.reset();
        note(error.what());
        return std::nullopt;
    }
}

Saving PostgresLandStore::do_save(const land::LandChanges& changes) {
    if (!seat_) {
        note("Load before saving");
        return Saving::Impossible;
    }
    try {
        const auto result = write(changes);
        if (result == Saving::Saved) {
            note({});
        }
        return result;
    } catch (const DatabaseError& error) {
        note(error.what());
        if (error.kind() == DatabaseError::Kind::TryAgain) {
            connection_.reset();
            return Saving::Unreachable;
        }
        is_uncertain_ = false;
        return error.kind() == DatabaseError::Kind::Overtaken ? Saving::Overtaken
                                                              : Saving::Impossible;
    }
}

Saving PostgresLandStore::write(const land::LandChanges& changes) {
    auto& open = connection();
    Transaction transaction{open};
    const auto mine = open.run(
        "UPDATE servers SET last_change = last_change + 1, last_id = greatest(last_id, $4) "
        "WHERE server = $1 AND epoch = $2 AND last_change = $3",
        Parameters{seat_->server, seat_->epoch, seat_->last_change, changes.last_id});
    if (mine.changed() != 1) {
        return explain_lost_seat();
    }
    versions_.forget_plans();
    PeopleWriter{open, versions_}.write(changes.people);
    LandWriter{open, versions_}.write(changes);
    log(changes);
    is_uncertain_ = true;
    transaction.commit();
    kept();
    return Saving::Saved;
}

Saving PostgresLandStore::explain_lost_seat() {
    const auto row = connection().run("SELECT epoch, last_change FROM servers WHERE server = $1",
                                      Parameters{seat_->server});
    const auto is_ours = row.size() == 1 && row.integer(0, 0) == seat_->epoch;
    if (is_ours && is_uncertain_ && row.integer(0, 1) == seat_->last_change + 1) {
        kept();
        return Saving::Saved;
    }
    note("Another server was started with the number " + std::to_string(seat_->server) +
         ". This one can store nothing any more");
    return Saving::Impossible;
}

void PostgresLandStore::kept() {
    versions_.carry_out_plans();
    ++seat_->last_change;
    is_uncertain_ = false;
}

void PostgresLandStore::log(const land::LandChanges& changes) {
    std::vector<std::int64_t> at;
    std::vector<PersonId> by;
    std::vector<land::Deed> deeds;
    std::vector<std::uint64_t> about;
    for (const auto& event : changes.log) {
        at.push_back(event.at.time_since_epoch().count());
        by.push_back(event.by);
        deeds.push_back(event.deed);
        about.push_back(event.about);
    }
    connection().run(
        "INSERT INTO land_log (server, change, at, by, deed, about) "
        "SELECT $1, $2, * FROM unnest($3::bigint[], $4::bigint[], $5::smallint[], $6::bigint[])",
        Parameters{seat_->server, seat_->last_change + 1, at, by, deeds, about});
}

Connection& PostgresLandStore::connection() {
    if (!connection_) {
        connection_.emplace(address_);
        if (const auto found = SchemaUpdate{*connection_}.version();
            found != SchemaUpdate::kVersion) {
            connection_.reset();
            throw DatabaseError{DatabaseError::Kind::TryAgain,
                                "The tables have version " + std::to_string(found) +
                                    ", but this server needs " +
                                    std::to_string(SchemaUpdate::kVersion) +
                                    ". Run vw_database update"};
        }
    }
    return *connection_;
}

void PostgresLandStore::take_seat(std::uint16_t server) {
    const auto row = connection().run(
        "INSERT INTO servers (server) VALUES ($1) "
        "ON CONFLICT (server) DO UPDATE SET epoch = servers.epoch + 1 "
        "RETURNING epoch, last_change, last_id",
        Parameters{server});
    seat_ = {.server = server,
             .epoch = row.integer(0, 0),
             .last_change = row.integer(0, 1),
             .last_id = row.id<std::uint64_t>(0, 2)};
    is_uncertain_ = false;
}

void PostgresLandStore::note(const std::string& problem) {
    if (problem != last_problem_ && report_) {
        report_(problem);
    }
    last_problem_ = problem;
}

}  // namespace vw::storage
