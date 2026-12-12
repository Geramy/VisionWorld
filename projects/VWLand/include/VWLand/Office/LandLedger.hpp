#pragma once

#include <VWLand/Access/PermissionResolver.hpp>
#include <VWLand/Office/LandBooks.hpp>

#include <cstddef>
#include <deque>
#include <memory>
#include <vector>

namespace vw::land {

/// Land as it is stored, and as it will be when everything that waits is stored too.
class LandLedger {
public:
    using Change = std::shared_ptr<const LandChanges>;

    /// Starts from what a store loaded.
    explicit LandLedger(const LandChanges& stored);

    // The permissions look into the books.
    LandLedger(const LandLedger&) = delete;
    LandLedger& operator=(const LandLedger&) = delete;

    /// What is true for players.
    [[nodiscard]] const LandBooks& stored() const { return stored_; }
    [[nodiscard]] const PermissionResolver& permissions() const { return permissions_; }

    /// What new requests are checked against.
    [[nodiscard]] const LandBooks& draft() const { return draft_; }
    [[nodiscard]] std::size_t waiting() const { return waiting_.size(); }

    void add(Change change);

    /// The change that has waited longest is stored now. Returns it.
    Change confirm();

    /// Takes everything that waits out of the draft.
    void give_up();

private:
    struct Waiting {
        Change change;
        LandChanges undo;
    };

    LandBooks stored_;
    LandBooks draft_;
    std::deque<Waiting> waiting_;
    PermissionResolver permissions_{stored_.land, stored_.regions, stored_.people, stored_.access};
};

}  // namespace vw::land
