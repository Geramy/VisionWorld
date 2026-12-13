#include <VWLand/Office/ModelCommands.hpp>

#include <VWLand/Office/ModelUse.hpp>

#include <set>

namespace vw::land {

ModelCommands::Result ModelCommands::add(const things::ModelFacts& facts,
                                         const ModelRules& rules) const {
    const auto& [form, pages, materials, kind] = facts;
    if (const auto* known = base_.books.models.find(form.file)) {
        return known->is_taken_away ? Result{Refusal::TakenAway} : Result{LandChanges{}};
    }
    if (kind == things::ModelKind::Thing && !form.is_valid()) {
        return Refusal::BadThing;
    }
    auto there = ModelUse{base_.books}.files();
    std::uint64_t new_bytes = form.bytes;
    for (const auto& page : pages) {
        new_bytes += there.insert(page.file).second ? page.bytes : 0;
    }
    auto bytes = new_bytes;
    std::uint32_t today = 0;
    base_.books.models.for_each([&](const ImportedModel& one) {
        if (one.importer == base_.by) {
            bytes += one.is_taken_away ? 0 : one.new_bytes;
            today += one.imported_at + std::chrono::hours{24} > base_.now ? 1U : 0U;
        }
    });
    if (bytes > rules.person_bytes || today >= rules.per_day) {
        return Refusal::ImportedEnough;
    }
    LandChanges changes;
    changes.models.put.push_back(
        {.form = form,
         .pages = pages,
         .materials = materials,
         .kind = kind,
         .new_bytes = new_bytes,
         .weight = rules.weights.of(new_bytes, form.triangles, materials),
         .importer = base_.by,
         .imported_at = base_.now});
    return changes;
}

}  // namespace vw::land
