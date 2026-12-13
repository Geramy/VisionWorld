#include <VWClientCore/Options/OptionList.hpp>

#include <algorithm>

namespace vw::client {

std::vector<Option> OptionList::for_target(const Target& target) const {
    std::vector<Option> found;
    for (const auto& [ability, option] : options_) {
        const bool has_ability = std::ranges::find(target.abilities, ability) != target.abilities.end();
        const bool is_known = std::ranges::find(found, option.id, &Option::id) != found.end();
        if (has_ability && !is_known && option.is_possible(target)) {
            found.push_back(option);
            if (option.name_for) {
                found.back().name = option.name_for(target);
            }
        }
    }
    std::ranges::stable_sort(found, {}, &Option::place);
    return found;
}

bool OptionList::act(std::string_view id, const Target& target) const {
    const auto found = for_target(target);
    const auto option = std::ranges::find(found, id, &Option::id);
    if (option == found.end()) {
        return false;
    }
    option->act(target);
    return true;
}

}  // namespace vw::client
