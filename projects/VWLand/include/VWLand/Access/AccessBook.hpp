#pragma once

#include <VWLand/Access/AccessList.hpp>
#include <VWLand/Core/Shelf.hpp>

namespace vw::land {

/// The access lists of all land. An area without one is open to visitors.
class AccessBook {
public:
    [[nodiscard]] const Shelf<AccessList>& lists() const { return lists_; }

    [[nodiscard]] const AccessList& of(AreaId area) const {
        static const auto kNew = AccessList::open_to_visitors(AreaId{});
        const auto* list = lists_.find(area);
        return list == nullptr ? kNew : *list;
    }

    void apply(const Changes<AccessList>& changes) { lists_.apply(changes); }

private:
    Shelf<AccessList> lists_;
};

}  // namespace vw::land
