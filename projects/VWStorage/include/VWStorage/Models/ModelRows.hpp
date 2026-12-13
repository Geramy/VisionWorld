#pragma once

#include <VWLand/Core/Changes.hpp>
#include <VWLand/Models/ImportedModel.hpp>
#include <VWStorage/Postgres/Connection.hpp>

namespace vw::storage {

/// Reads and writes what people imported, inside the caller's transaction.
class ModelRows {
public:
    using Models = land::Changes<land::ImportedModel>;

    explicit ModelRows(Connection& connection) : connection_(connection) {}

    void load(Models& all);
    /// After new people are there, and before new things are.
    void write(const Models& changes);

private:
    void put(const land::ImportedModel& model);

    Connection& connection_;
};

}  // namespace vw::storage
