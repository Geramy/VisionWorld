#include <VWInventory/Rules/FreeNames.hpp>

#include <VWLand/Core/Name.hpp>
#include <VWShared/Text/PlainText.hpp>

#include <cctype>

namespace vw::inventory {
namespace {

/// "Chair" for "Chair 2", so that a copy of a copy is no "Chair 2 2".
std::string without_number(const std::string& name) {
    auto end = name.size();
    while (end > 0 && std::isdigit(static_cast<unsigned char>(name[end - 1])) != 0) {
        --end;
    }
    return end < name.size() && end > 1 && name[end - 1] == ' ' ? name.substr(0, end - 1) : name;
}

}  // namespace

FreeNames::FreeNames(const EntryTree& tree, EntryId folder) {
    for (const auto id : tree.children_of(folder)) {
        taken_.insert(tree.name_of(id));
    }
}

std::string FreeNames::take(const std::string& name) {
    if (taken_.insert(name).second) {
        return name;
    }
    const auto base = without_number(name);
    for (std::size_t number = 2;; ++number) {
        const auto end = " " + std::to_string(number);
        auto tried = PlainText::shortened(base, PlainText::Lines::One,
                                          land::kMaxNameBytes - end.size()) + end;
        if (taken_.insert(tried).second) {
            return tried;
        }
    }
}

}  // namespace vw::inventory
