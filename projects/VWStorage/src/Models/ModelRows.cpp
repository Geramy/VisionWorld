#include <VWStorage/Models/ModelRows.hpp>

#include <map>
#include <optional>

namespace vw::storage {

void ModelRows::load(Models& all) {
    std::map<Sha256::Digest, std::vector<things::ModelPage>> pages;
    const auto files = connection_.run("SELECT model, file, bytes FROM model_pages ORDER BY model, place");
    for (int i = 0; i < files.size(); ++i) {
        pages[files.key(i, 0)].push_back({files.key(i, 1), files.id<std::uint32_t>(i, 2)});
    }
    const auto rows = connection_.run(
        "SELECT model, bytes, triangles, size_x, size_y, size_z, materials, new_bytes, weight, "
        "importer, imported_at, is_taken_away, kind FROM imported_models ORDER BY model");
    const auto whole = [&](int row, int column) {
        return static_cast<std::int32_t>(rows.integer(row, column));
    };
    for (int i = 0; i < rows.size(); ++i) {
        const auto name = rows.key(i, 0);
        all.put.push_back(
            {.form = {.file = name,
                      .bytes = rows.id<std::uint32_t>(i, 1),
                      .triangles = rows.id<std::uint32_t>(i, 2),
                      .made = {.x = whole(i, 3), .y = whole(i, 4), .z = whole(i, 5)}},
             .pages = std::move(pages[name]),
             .materials = rows.id<std::uint32_t>(i, 6),
             .kind = static_cast<things::ModelKind>(rows.integer(i, 12)),
             .new_bytes = rows.id<std::uint64_t>(i, 7),
             .weight = rows.id<std::uint64_t>(i, 8),
             .importer = rows.optional_id<PersonId>(i, 9).value_or(PersonId{}),
             .imported_at = land::Time{land::Time::duration{rows.integer(i, 10)}},
             .is_taken_away = rows.boolean(i, 11)});
    }
}

void ModelRows::write(const Models& changes) {
    if (!changes.gone.empty()) {
        const std::vector<std::optional<Sha256::Digest>> gone{changes.gone.begin(), changes.gone.end()};
        connection_.run("DELETE FROM imported_models WHERE model = ANY($1::bytea[])", Parameters{gone});
    }
    for (const auto& model : changes.put) {
        put(model);
    }
}

void ModelRows::put(const land::ImportedModel& model) {
    const auto& form = model.form;
    const auto importer = model.importer == PersonId{} ? std::nullopt : std::optional{model.importer};
    const auto is_new =
        connection_
            .run("INSERT INTO imported_models (model, bytes, triangles, size_x, size_y, size_z, "
                 "materials, new_bytes, weight, importer, imported_at, is_taken_away, kind) "
                 "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11, $12, $13) "
                 "ON CONFLICT (model) DO UPDATE SET importer = excluded.importer, "
                 "is_taken_away = excluded.is_taken_away RETURNING xmax = 0",
                 Parameters{form.file, form.bytes, form.triangles, form.made.x, form.made.y,
                            form.made.z, model.materials, model.new_bytes, model.weight, importer,
                            model.imported_at.time_since_epoch().count(), model.is_taken_away,
                            static_cast<int>(model.kind)})
            .boolean(0, 0);
    for (std::size_t place = 0; is_new && place < model.pages.size(); ++place) {
        connection_.run("INSERT INTO model_pages (model, place, file, bytes) VALUES ($1, $2, $3, $4)",
                        Parameters{form.file, place, model.pages[place].file, model.pages[place].bytes});
    }
}

}  // namespace vw::storage
