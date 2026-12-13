#include <VWInventory/Tree/NameSearch.hpp>

#include <VWShared/Inventory/HomeFolders.hpp>
#include <VWShared/Text/LetterCase.hpp>

#include <algorithm>
#include <string>
#include <tuple>

namespace vw::inventory {

std::vector<EntryId> NameSearch::find(const EntryTree& tree, std::string_view text,
                                      std::size_t most) {
    struct Hit {
        bool is_inside = false;
        land::Time changed_at;
        EntryId id{};
    };
    const auto wanted = LetterCase::lowered(text);
    std::vector<Hit> hits;
    std::vector<EntryId> folders{kTop};
    for (const auto& home : HomeFolders::kAll) {
        if (home.id != HomeFolders::kTrash) {
            folders.push_back(home.id);
        }
    }
    while (!wanted.empty() && !folders.empty()) {
        const auto folder = folders.back();
        folders.pop_back();
        for (const auto id : tree.children_of(folder)) {
            const auto& entry = *tree.find(id);
            if (entry.is_folder()) {
                folders.push_back(id);
            }
            const auto place = LetterCase::lowered(entry.name).find(wanted);
            if (place != std::string::npos) {
                hits.push_back({.is_inside = place > 0, .changed_at = entry.changed_at, .id = id});
            }
        }
    }
    std::ranges::sort(hits, [](const Hit& one, const Hit& other) {
        return std::tuple{one.is_inside, other.changed_at, other.id} <
               std::tuple{other.is_inside, one.changed_at, one.id};
    });
    hits.resize(std::min(hits.size(), most));
    std::vector<EntryId> found;
    found.reserve(hits.size());
    for (const auto& hit : hits) {
        found.push_back(hit.id);
    }
    return found;
}

}  // namespace vw::inventory
