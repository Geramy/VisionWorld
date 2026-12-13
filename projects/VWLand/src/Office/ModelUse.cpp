#include <VWLand/Office/ModelUse.hpp>

namespace vw::land {

std::optional<Refusal> ModelUse::objection_to(const things::ModelForm& model) const {
    const auto* known = books_.models.find(model.file);
    if (known == nullptr || known->form != model) {
        return Refusal::NoSuchThing;
    }
    return known->is_taken_away ? std::optional{Refusal::TakenAway} : std::nullopt;
}

things::Thing ModelUse::seen_by(PersonId viewer, const PlacedThing& placed) const {
    auto thing = placed.thing;
    if (!thing.form.model) {
        return thing;
    }
    const auto* model = books_.models.find(thing.form.model->file);
    const auto is_hidden = [&](PersonId person) {
        const auto* found = books_.people.people().find(person);
        return (found != nullptr && found->has_hidden_things) ||
               books_.people.has_blocked(viewer, person);
    };
    if (model == nullptr || model->is_taken_away || is_hidden(model->importer) ||
        is_hidden(thing.owner)) {
        thing.form.model.reset();
    }
    return thing;
}

std::vector<things::ModelForm> ModelUse::without_things(Time since) const {
    const auto used = with_things();
    std::vector<things::ModelForm> unused;
    books_.models.for_each([&](const ImportedModel& model) {
        if (!model.is_taken_away && !used.contains(model.key()) &&
            (model.imported_at < since || model.importer == PersonId{})) {
            unused.push_back(model.form);
        }
    });
    return unused;
}

std::set<Sha256::Digest> ModelUse::files() const {
    std::set<Sha256::Digest> files;
    books_.models.for_each([&](const ImportedModel& model) {
        if (!model.is_taken_away) {
            files.insert(model.key());
            for (const auto& page : model.pages) {
                files.insert(page.file);
            }
        }
    });
    return files;
}

std::set<Sha256::Digest> ModelUse::with_things() const {
    std::set<Sha256::Digest> used;
    books_.things.things().for_each([&](const PlacedThing& placed) {
        if (placed.thing.form.model) {
            used.insert(placed.thing.form.model->file);
        }
    });
    return used;
}

}  // namespace vw::land
