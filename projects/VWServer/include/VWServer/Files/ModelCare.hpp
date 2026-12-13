#pragma once

#include <VWLand/Office/ModelUse.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Things/ModelForm.hpp>

#include <chrono>
#include <vector>

namespace vw::server {

/// Clears away what was imported and is used by nobody any more: once a day, when the world
/// starts, and when somebody had their data removed.
class ModelCare {
public:
    explicit ModelCare(std::chrono::hours unused_for) : unused_for_(unused_for) {}

    void look_now() { next_at_ = {}; }

    /// One step of the world. The inventories know who keeps what, and tell it later.
    void step(auto& records, auto& inventories, auto& files, TimePoint now) {
        const auto& books = records.books();
        if (now >= next_at_) {
            next_at_ = now + kPause;
            const auto since =
                std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()) - unused_for_;
            inventories.find_unused(land::ModelUse{books}.without_things(since));
            files.sweep(books);
        }
        std::vector<Sha256::Digest> gone;
        for (const auto& model : inventories.take_unused()) {
            gone.push_back(model.file);
        }
        if (!gone.empty()) {
            records.forget_models(gone);
        }
    }

private:
    static constexpr std::chrono::hours kPause{24};

    std::chrono::hours unused_for_;
    TimePoint next_at_{};
};

}  // namespace vw::server
