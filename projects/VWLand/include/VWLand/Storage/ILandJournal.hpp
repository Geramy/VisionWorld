#pragma once

#include <VWLand/Office/LandLedger.hpp>
#include <VWLand/Storage/Saving.hpp>

#include <memory>
#include <utility>
#include <vector>

namespace vw::land {

/// What became of the change that waited longest.
struct Finished {
    /// Never `Unreachable`, as such a change goes on waiting.
    Saving result = Saving::Saved;
    /// All land as another server left it, when that overtook the change.
    std::unique_ptr<LandLedger> fresh;
};

/// CRTP base of what brings changes to a store in the order they were added.
/// Derived provides:
///   bool do_has_room() const;
///   void do_add(LandLedger::Change change);
///   std::vector<Finished> do_take_finished();
///   void do_restart();
template <typename Derived>
class ILandJournal {
public:
    [[nodiscard]] bool has_room() const { return self().do_has_room(); }

    /// Only when there is room.
    void add(LandLedger::Change change) { self().do_add(std::move(change)); }

    /// One for each finished change, oldest first. After one that was not saved
    /// nothing more is stored, as later changes were built on it, until `restart`.
    [[nodiscard]] std::vector<Finished> take_finished() { return self().do_take_finished(); }

    /// Forgets all changes that were added so far, and goes on with new ones.
    void restart() { self().do_restart(); }

protected:
    ILandJournal() = default;
    ~ILandJournal() = default;
    ILandJournal(const ILandJournal&) = default;
    ILandJournal& operator=(const ILandJournal&) = default;

private:
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::land
