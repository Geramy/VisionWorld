#pragma once

#include <VWLand/Storage/ILandJournal.hpp>
#include <VWLand/Storage/ILandStore.hpp>

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace vw::land {

/// Stores each change while it is added, for a store that answers at once.
template <typename Store>
class DirectJournal : public ILandJournal<DirectJournal<Store>> {
public:
    DirectJournal(Store& store, std::uint16_t server) : store_(store), server_(server) {}

private:
    friend class ILandJournal<DirectJournal<Store>>;

    [[nodiscard]] bool do_has_room() const { return true; }

    void do_add(const LandLedger::Change& change) {
        if (!is_broken_) {
            finished_.push_back(saved(*change));
            is_broken_ = finished_.back().result != Saving::Saved;
        }
    }

    [[nodiscard]] Finished saved(const LandChanges& change) {
        const auto result = store_.save(change);
        if (result == Saving::Saved) {
            return {};
        }
        const auto stored = result == Saving::Overtaken ? store_.load(server_) : std::nullopt;
        return stored ? Finished{Saving::Overtaken, std::make_unique<LandLedger>(*stored)}
                      : Finished{Saving::Impossible, nullptr};
    }

    [[nodiscard]] std::vector<Finished> do_take_finished() { return std::exchange(finished_, {}); }

    void do_restart() {
        finished_.clear();
        is_broken_ = false;
    }

    Store& store_;
    std::uint16_t server_;
    std::vector<Finished> finished_;
    bool is_broken_ = false;
};

}  // namespace vw::land
