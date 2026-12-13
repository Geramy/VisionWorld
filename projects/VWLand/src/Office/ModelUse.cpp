#include <VWLand/Office/ModelUse.hpp>

namespace vw::land {

std::optional<Refusal> ModelUse::objection_to(const things::ModelForm& model) const {
    const auto* known = books_.models.find(model.file);
    if (known == nullptr || known->kind != things::ModelKind::Thing || known->form != model) {
        return Refusal::NoSuchThing;
    }
    return known->is_taken_away ? std::optional{Refusal::TakenAway} : std::nullopt;
}

std::optional<Refusal> ModelUse::objection_to_skin(const Sha256::Digest& skin) const {
    const auto* known = books_.models.find(skin);
    if (known == nullptr || known->kind != things::ModelKind::Skin) {
        return Refusal::NoSuchItem;
    }
    return known->is_taken_away ? std::optional{Refusal::TakenAway} : std::nullopt;
}

std::optional<avatar::AvatarLook> ModelUse::look_of(PersonId person) const {
    const auto* found = books_.people.people().find(person);
    if (found == nullptr || !found->look) {
        return std::nullopt;
    }
    auto look = *found->look;
    if (look.painted_skin() && (objection_to_skin(*look.painted_skin()) || is_hidden(person) ||
                                is_hidden(books_.models.find(*look.painted_skin())->importer))) {
        look.set_painted_skin({});
    }
    return look;
}

things::Thing ModelUse::seen_by(PersonId viewer, const PlacedThing& placed) const {
    auto thing = placed.thing;
    if (!thing.form.model) {
        return thing;
    }
    const auto* model = books_.models.find(thing.form.model->file);
    const auto is_unseen = [&](PersonId person) {
        return is_hidden(person) || books_.people.has_blocked(viewer, person);
    };
    if (model == nullptr || model->is_taken_away || is_unseen(model->importer) ||
        is_unseen(thing.owner)) {
        thing.form.model.reset();
    }
    return thing;
}

std::vector<things::ModelForm> ModelUse::unused(Time since) const {
    const auto in_use = used();
    std::vector<things::ModelForm> all;
    books_.models.for_each([&](const ImportedModel& model) {
        if (!model.is_taken_away && !in_use.contains(model.key()) &&
            (model.imported_at < since || model.importer == PersonId{})) {
            all.push_back(model.form);
        }
    });
    return all;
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

std::set<Sha256::Digest> ModelUse::used() const {
    std::set<Sha256::Digest> used;
    books_.things.things().for_each([&](const PlacedThing& placed) {
        if (placed.thing.form.model) {
            used.insert(placed.thing.form.model->file);
        }
    });
    books_.people.people().for_each([&](const Person& person) {
        if (person.look && person.look->painted_skin()) {
            used.insert(*person.look->painted_skin());
        }
    });
    return used;
}

bool ModelUse::is_hidden(PersonId person) const {
    const auto* found = books_.people.people().find(person);
    return found != nullptr && found->has_hidden_things;
}

}  // namespace vw::land
