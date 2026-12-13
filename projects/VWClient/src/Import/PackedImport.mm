#include <VWClient/Import/PackedImport.hpp>

#include <VWClient/Import/ImportFiles.hpp>
#include <VWScanCore/Model/StandModel.hpp>
#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWShared/Things/ImportLimits.hpp>

#include <format>
#include <memory>
#include <numeric>
#include <utility>

namespace vw::client {
namespace {

using things::ImportLimits;

/// What can be told before seconds are spent on packing it.
std::string problem_with(const scan::Model& model) {
    const auto& finest = model.levels.front();
    if (finest.triangles() > ImportLimits::kPlacedTriangles) {
        return std::format("Too detailed to be placed: {} triangles, {} fit. Make it simpler in the tool that made it.",
                           finest.triangles(), ImportLimits::kPlacedTriangles);
    }
    if (model.materials.size() > ImportLimits::kMaterials) {
        return std::format("It has {} materials, and the world takes at most {}. Join some of them in the tool that "
                           "made it.",
                           model.materials.size(), ImportLimits::kMaterials);
    }
    return {};
}

FileLink::Sending sending(ImportFiles::File file, files::FileKind kind) {
    return {file.name, kind, std::make_shared<const ByteBuffer>(std::move(file.bytes))};
}

}  // namespace

PackedImport PackedImport::make(const scan::Model& source, const PreviewLink::Report& seen) {
    PackedImport made{.problem = problem_with(source), .scale = seen.scale, .is_tipped = seen.is_tipped};
    if (!made.problem.empty()) {
        return made;
    }
    auto all = ImportFiles::make(scan::standing(source, seen.scale, seen.is_tipped));
    const auto file = scan::ModelFile::read(all.model.bytes);
    if (!file) {
        made.problem = all.pages.size() > ImportLimits::kPages
                           ? std::format("Its pictures fill {} pages of 1024 x 1024, and the world takes at most {}. "
                                         "Use fewer or smaller pictures.",
                                         all.pages.size(), ImportLimits::kPages)
                           : "The world cannot keep it. Something in it has no usual size or place.";
        return made;
    }
    made.form = file->facts(all.model.bytes).form;
    if (!made.form.is_valid()) {
        made.problem = made.form.bytes > ImportLimits::kShapeBytes
                           ? std::format("Its shape takes {} MB, and the world takes at most {}. Make it simpler in the "
                                         "tool that made it.",
                                         (made.form.bytes >> 20U) + 1, ImportLimits::kShapeBytes >> 20U)
                           : "The world takes nothing longer than 100 m or shorter than 1 cm.";
        return made;
    }
    for (auto& page : all.pages) {
        made.files.push_back(sending(std::move(page), files::FileKind::Page));
    }
    made.files.push_back(sending(std::move(all.model), files::FileKind::Model));
    return made;
}

std::size_t PackedImport::bytes() const {
    return std::accumulate(files.begin(), files.end(), std::size_t{0},
                           [](std::size_t sum, const auto& file) { return sum + file.content->size(); });
}

}  // namespace vw::client
