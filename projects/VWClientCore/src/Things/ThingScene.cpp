#include <VWClientCore/Things/ThingScene.hpp>

#include <VWClientCore/Things/ShapeMesh.hpp>
#include <VWClientCore/World/FrameTurn.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace vw::client {
namespace {

using avatar::Vector3;

Vector3 cross(const Vector3& a, const Vector3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

/// Square metres of the usual triangle.
float triangle_area(const ShapeMesh& mesh) {
    const auto& corners = mesh.corners();
    const auto place = [&](std::size_t corner) { return mesh.points()[corners[corner]].place; };
    float area = 0.0F;
    for (std::size_t i = 0; i + 2 < corners.size(); i += 3) {
        const auto twice = cross(place(i + 1) - place(i), place(i + 2) - place(i));
        area += std::hypot(twice.x, twice.y, twice.z) / 2.0F;
    }
    return area / static_cast<float>(corners.size() / 3);
}

things::ThingPlace corner_of(const things::ThingSquare& square) {
    constexpr auto kSteps = static_cast<std::int32_t>(things::ThingPlace::kStepsPerMetre) *
                            things::ThingSquare::kSizeMetres;
    return {.x = square.x * kSteps, .y = 0, .z = square.z * kSteps};
}

}  // namespace

ThingScene::ThingScene(SceneList& list) : list_(list) {
    std::ranges::transform(things::kShapes, models_.begin(), [&](const things::ShapeFacts& facts) {
        return list_.models().add(model_of(facts.shape));
    });
}

SceneModel ThingScene::model_of(things::Shape shape) {
    static_assert(ShapeMesh::kLevels <= SceneModel::kMostLevels);
    SceneModel model;
    std::size_t triangles = 0;
    for (std::size_t level = 0; level < ShapeMesh::kLevels; ++level) {
        const ShapeMesh mesh{shape, level};
        // Flat shapes are the same in all levels.
        if (mesh.corners().size() == triangles) {
            break;
        }
        triangles = mesh.corners().size();
        model.triangle_areas[level] = triangle_area(mesh);
        model.levels = level + 1;
    }
    return model;
}

const things::ShapeFacts* ThingScene::shape_of(std::uint32_t model) const {
    const auto found = std::ranges::find(models_, model);
    return found == models_.end()
               ? nullptr
               : &things::kShapes[static_cast<std::size_t>(found - models_.begin())];
}

SceneStand ThingScene::stand_of(const land::CityPlace& city, const things::ThingPlace& corner) const {
    const things::CityFrame frame{city};
    const auto place = scene_.from(frame.world(corner));
    const auto turn = FrameTurn::between(scene_.frame(), frame.axes());
    return {.place = {place.x(), place.y(), place.z()}, .turn = {turn.x, turn.y, turn.z, turn.w}};
}

void ThingScene::follow(const ThingsMoment& things, const Scene& scene) {
    const bool is_moved = !(scene_ == scene);
    scene_ = scene;
    const bool hides_others = things.hidden != hidden_;
    if (hides_others) {
        hidden_ = things.hidden;
    }
    std::erase_if(squares_, [&](const auto& entry) {
        const bool is_gone = !things.squares.contains(entry.first);
        if (is_gone) {
            list_.remove(entry.second.cell);
        }
        return is_gone;
    });
    for (const auto& [key, known] : things.squares) {
        const auto [entry, is_new] = squares_.try_emplace(key);
        auto& square = entry->second;
        if (is_new) {
            square.cell = list_.add();
        }
        if (is_new || is_moved) {
            list_.place(square.cell, stand_of(key.city, corner_of(key)));
        }
        const bool is_other = square.things != known;
        if (is_other) {
            square.things = known;
            fill(corner_of(key), square);
        }
        const bool has_loose =
            is_other && std::ranges::any_of(*square.things, [](const things::Thing& thing) {
                return thing.hold == things::Hold::Loose;
            });
        if (is_other ? (!hidden_.empty() || has_loose) : hides_others) {
            hide(square);
        }
    }
    if (is_moved || things.own != own_) {
        own_ = things.own;
        show_own(own_);
    }
}

void ThingScene::show(const things::ModelForm& form, std::uint32_t model) {
    imported_.insert_or_assign(form.file, Imported{.form = form, .model = model, .last_use = {}});
    const auto has_it = [&](const things::Thing& thing) {
        return thing.form.model && thing.form.model->file == form.file;
    };
    for (auto& [key, square] : squares_) {
        if (square.things && std::ranges::any_of(*square.things, has_it)) {
            // So the next follow() fills it anew.
            square.things = nullptr;
        }
    }
    if (std::ranges::any_of(own_, has_it, &CityThing::thing)) {
        own_.clear();
    }
}

std::vector<things::ModelForm> ThingScene::let_go(TimePoint now) {
    constexpr std::chrono::seconds kPause{10};
    if (imported_.empty() || now < next_look_) {
        return {};
    }
    next_look_ = now + kPause;
    const auto use = [&](const things::Thing& thing) {
        const auto known = thing.form.model ? imported_.find(thing.form.model->file) : imported_.end();
        if (known != imported_.end()) {
            known->second.last_use.use(now);
        }
    };
    for (const auto& [key, square] : squares_) {
        if (square.things) {
            std::ranges::for_each(*square.things, use);
        }
    }
    std::ranges::for_each(own_, use, &CityThing::thing);
    std::vector<things::ModelForm> left;
    std::erase_if(imported_, [&](const auto& entry) {
        const bool is_unused = entry.second.model && !entry.second.last_use.is_recent(now);
        if (is_unused) {
            left.push_back(entry.second.form);
        }
        return is_unused;
    });
    return left;
}

std::uint32_t ThingScene::model_for(const things::ThingForm& form) {
    if (form.model) {
        const auto [known, is_new] =
            imported_.try_emplace(form.model->file, Imported{.form = *form.model, .model = {}, .last_use = {}});
        if (known->second.model) {
            return *known->second.model;
        }
        if (is_new) {
            unknown_.push_back(*form.model);
        }
    }
    const auto shape = std::ranges::find(things::kShapes, form.shape, &things::ShapeFacts::shape);
    return models_[static_cast<std::size_t>(shape - things::kShapes.begin())];
}

SceneThing ThingScene::scene_thing(const things::Thing& thing, const Vector3& place) {
    const auto raw_id = static_cast<std::uint64_t>(thing.id);
    const bool is_model = thing.form.model.has_value();
    return {.model = model_for(thing.form),
            .place = place,
            .turn = thing.pose.turn.rotation(),
            .size = thing.form.size.metres(),
            .record = is_model ? static_cast<std::uint32_t>(raw_id & 0xFFFFFFFFULL)
                               : static_cast<std::uint32_t>(thing.form.material),
            .color = is_model ? static_cast<std::uint32_t>(raw_id >> 32U) : thing.form.color};
}

void ThingScene::fill(const things::ThingPlace& corner, const Square& square) {
    filling_.clear();
    for (const auto& thing : *square.things) {
        const auto& at = thing.pose.place;
        const things::ThingPlace inside{.x = at.x - corner.x, .y = at.y, .z = at.z - corner.z};
        filling_.push_back(scene_thing(thing, inside.metres()));
    }
    list_.fill(square.cell, filling_);
}

void ThingScene::hide(const Square& square) {
    for (std::size_t i = 0; i < square.things->size(); ++i) {
        const auto& thing = (*square.things)[i];
        const bool is_hidden = thing.hold == things::Hold::Loose ||
                               std::ranges::binary_search(hidden_, thing.id);
        list_.hide(square.cell, i, is_hidden);
    }
}

void ThingScene::show_own(const std::vector<CityThing>& own) {
    while (own_cells_.size() < own.size()) {
        own_cells_.push_back(list_.add());
    }
    for (std::size_t i = 0; i < own_cells_.size(); ++i) {
        filling_.clear();
        if (i < own.size()) {
            list_.place(own_cells_[i], stand_of(own[i].city, own[i].thing.pose.place));
            filling_.push_back(scene_thing(own[i].thing, {}));
        }
        list_.fill(own_cells_[i], filling_);
    }
}

}  // namespace vw::client
