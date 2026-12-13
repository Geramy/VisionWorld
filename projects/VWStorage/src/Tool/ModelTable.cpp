#include <VWStorage/Tool/ModelTable.hpp>

#include <VWFiles/Shelf/FileName.hpp>

namespace vw::storage {

std::vector<std::string> ModelTable::lines_about(PersonId person) {
    const auto rows = connection_.run(
        "SELECT model, triangles, materials, new_bytes, weight, is_taken_away, "
        "(SELECT count(*) FROM things WHERE things.model = imported_models.model) "
        "FROM imported_models WHERE importer = $1 ORDER BY imported_at DESC, model",
        Parameters{person});
    std::vector<std::string> lines{std::to_string(rows.size()) + " imported"};
    for (int i = 0; i < rows.size(); ++i) {
        const auto number = [&](int column) { return std::to_string(rows.integer(i, column)); };
        lines.push_back(files::FileName::of(rows.key(i, 0)) + ": " + number(1) + " triangles, " +
                        number(2) + " materials, " + number(3) + " new bytes, weight " + number(4) +
                        (rows.boolean(i, 5) ? ", taken away" : ", stands in " + number(6) + " places"));
    }
    return lines;
}

}  // namespace vw::storage
