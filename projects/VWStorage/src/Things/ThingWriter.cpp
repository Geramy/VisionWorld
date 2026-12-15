#include <VWStorage/Things/ThingWriter.hpp>

namespace vw::storage {

void ThingWriter::take_away(const land::LandChanges& changes) {
    if (!changes.sent_home.empty()) {
        connection_.run(
            "INSERT INTO things_at_home SELECT * FROM things WHERE thing = ANY($1::bigint[])",
            Parameters{changes.sent_home});
    }
    if (!changes.things.gone.empty()) {
        connection_.run("DELETE FROM things WHERE thing = ANY($1::bigint[])",
                        Parameters{changes.things.gone});
    }
}

void ThingWriter::put(const land::LandChanges& changes) {
    for (const auto& placed : changes.things.put) {
        const auto& thing = placed.thing;
        const auto& size = thing.form.size;
        const auto& [place, turn] = thing.pose;
        connection_.run(
            "INSERT INTO things (thing, city, owner, placed_at, shape, material, color, hold, "
            "size_x, size_y, size_z, x, y, z, turn_x, turn_y, turn_z, turn_w, "
            "model) VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11, $12, $13, $14, $15, $16, $17, "
            "$18, $19) ON CONFLICT (thing) DO UPDATE SET shape = excluded.shape, "
            "material = excluded.material, color = excluded.color, hold = excluded.hold, "
            "size_x = excluded.size_x, size_y = excluded.size_y, size_z = excluded.size_z, "
            "x = excluded.x, y = excluded.y, z = excluded.z, turn_x = excluded.turn_x, "
            "turn_y = excluded.turn_y, turn_z = excluded.turn_z, turn_w = excluded.turn_w",
            Parameters{thing.id, placed.city, thing.owner,
                       placed.placed_at.time_since_epoch().count(), thing.form.shape,
                       thing.form.material, thing.form.color,
                       things::pack_hold(thing.hold, thing.interactable, thing.collision), size.x,
                       size.y, size.z,
                       place.x, place.y, place.z, turn.x, turn.y, turn.z, turn.w,
                       thing.form.model ? std::optional{thing.form.model->file} : std::nullopt});
    }
}

}  // namespace vw::storage
