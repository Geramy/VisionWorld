#include <VWStorage/Things/ThingLoader.hpp>

#include <VWLand/Core/KeyHash.hpp>

#include <cstdint>
#include <map>
#include <unordered_map>

namespace vw::storage {

void ThingLoader::load(land::LandChanges& all) {
    std::unordered_map<AreaId, land::CityPlace, land::KeyHash> places;
    for (const auto& city : all.land.cities.put) {
        places.emplace(city.id, city.place);
    }
    const auto rows = connection_.run(
        "SELECT thing, city, owner, placed_at, shape, material, color, hold, size_x, size_y, "
        "size_z, x, y, z, turn_x, turn_y, turn_z, turn_w, model FROM things ORDER BY thing");
    std::map<Sha256::Digest, const things::ModelForm*> models;
    for (const auto& model : all.models.put) {
        models.emplace(model.key(), &model.form);
    }
    all.things.put.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        const auto whole = [&](int column) {
            return static_cast<std::int32_t>(rows.integer(i, column));
        };
        const auto small = [&](int column) {
            return static_cast<std::int16_t>(rows.integer(i, column));
        };
        things::ThingForm form{
            .shape = static_cast<things::Shape>(rows.integer(i, 4)),
            .material = static_cast<things::Material>(rows.integer(i, 5)),
            .color = static_cast<std::uint32_t>(rows.integer(i, 6)),
            .size = {.x = whole(8), .y = whole(9), .z = whole(10)}};
        if (!rows.is_null(i, 18)) {
            form.model = *models.at(rows.key(i, 18));
        }
        const things::ThingPose pose{
            .place = {.x = whole(11), .y = whole(12), .z = whole(13)},
            .turn = {.x = small(14), .y = small(15), .z = small(16), .w = small(17)}};
        const auto city = rows.id<AreaId>(i, 1);
        const auto packed_hold = static_cast<std::uint8_t>(rows.integer(i, 7));
        all.things.put.push_back(
            {.thing = {.id = rows.id<ThingId>(i, 0),
                       .form = form,
                       .pose = pose,
                       .hold = things::unpack_hold(packed_hold),
                       .interactable = things::unpack_interactable(packed_hold),
                       .owner = rows.id<PersonId>(i, 2),
                       .collision = things::unpack_collision(packed_hold)},
             .city = city,
             .place = places.at(city),
             .placed_at = land::Time{land::Time::duration{rows.integer(i, 3)}}});
    }
}

}  // namespace vw::storage
