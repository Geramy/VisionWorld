#include <VWStorage/Tool/ModelTable.hpp>

#include <VWFiles/Shelf/FileName.hpp>
#include <VWShared/Avatar/LookWire.hpp>
#include <VWShared/Things/ModelFacts.hpp>

namespace vw::storage {

std::vector<std::string> ModelTable::lines_about(PersonId person) {
    const auto rows = connection_.run(
        "SELECT model, triangles, materials, new_bytes, weight, is_taken_away, kind, "
        "(SELECT count(*) FROM things WHERE things.model = imported_models.model) "
        "FROM imported_models WHERE importer = $1 ORDER BY imported_at DESC, model",
        Parameters{person});
    std::vector<std::string> lines{std::to_string(rows.size()) + " imported"};
    for (int i = 0; i < rows.size(); ++i) {
        const auto number = [&](int column) { return std::to_string(rows.integer(i, column)); };
        const auto is_skin = rows.integer(i, 6) == static_cast<int>(things::ModelKind::Skin);
        const auto looks = is_skin ? "painted skin, " : number(1) + " triangles, " + number(2) + " materials, ";
        lines.push_back(files::FileName::of(rows.key(i, 0)) + ": " + looks + number(3) + " new bytes, weight " +
                        number(4) +
                        (rows.boolean(i, 5) ? ", taken away" : ", stands in " + number(7) + " places"));
    }
    if (const auto skin = skin_of(person)) {
        lines.push_back("wears " + *skin);
    }
    return lines;
}

std::optional<std::string> ModelTable::skin_of(PersonId person) {
    const auto rows = connection_.run("SELECT look FROM people WHERE person = $1", Parameters{person});
    const auto look = rows.size() == 0 || rows.is_null(0, 0) ? std::nullopt : avatar::LookWire::from_bytes(rows.bytes(0, 0));
    if (!look || !look->painted_skin()) {
        return std::nullopt;
    }
    const auto& skin = *look->painted_skin();
    const auto known = connection_.run("SELECT importer FROM imported_models WHERE model = $1", Parameters{skin});
    const auto importer = known.size() == 0 ? std::nullopt : known.optional_id<PersonId>(0, 0);
    return files::FileName::of(skin) + ", brought by " +
           (importer ? "person " + std::to_string(static_cast<std::uint64_t>(*importer)) : "nobody who is still here");
}

}  // namespace vw::storage
