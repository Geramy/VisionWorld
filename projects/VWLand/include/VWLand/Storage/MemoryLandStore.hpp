#pragma once

#include <VWLand/Core/Shelf.hpp>
#include <VWLand/Storage/ILandStore.hpp>

#include <map>
#include <vector>

namespace vw::land {

/// Keeps land for as long as the program runs.
class MemoryLandStore : public ILandStore<MemoryLandStore> {
public:
    [[nodiscard]] const std::vector<LandEvent>& log() const { return log_; }
    [[nodiscard]] const std::vector<PlacedThing>& sent_home() const { return sent_home_; }

private:
    friend class ILandStore<MemoryLandStore>;

    [[nodiscard]] std::optional<LandChanges> do_load(std::uint16_t server) const;
    [[nodiscard]] Saving do_save(const LandChanges& changes);

    Shelf<City> cities_;
    Shelf<LandArea> areas_;
    Shelf<Region> regions_;
    Shelf<Person> people_;
    Shelf<Identity> identities_;
    Shelf<Device> devices_;
    Shelf<Friendship> friendships_;
    Shelf<Block> blocks_;
    Shelf<Group> groups_;
    Shelf<AccessList> access_;
    Shelf<PlacedThing> things_;
    Shelf<ImportedModel> models_;
    std::vector<PlacedThing> sent_home_;
    std::vector<LandEvent> log_;
    std::map<std::uint16_t, std::uint64_t> last_ids_;
};

}  // namespace vw::land
