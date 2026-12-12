#include <VWLand/Office/LandLedger.hpp>

#include <utility>

namespace vw::land {

LandLedger::LandLedger(const LandChanges& stored) {
    stored_.apply(stored);
    draft_.apply(stored);
}

void LandLedger::add(Change change) {
    auto undo = draft_.undo_of(*change);
    draft_.apply(*change);
    waiting_.push_back({std::move(change), std::move(undo)});
}

LandLedger::Change LandLedger::confirm() {
    auto change = std::move(waiting_.front().change);
    waiting_.pop_front();
    stored_.apply(*change);
    return change;
}

void LandLedger::give_up() {
    while (!waiting_.empty()) {
        draft_.apply(waiting_.back().undo);
        waiting_.pop_back();
    }
}

}  // namespace vw::land
