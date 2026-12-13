#pragma once

#include <VWClient/Render/PeopleShelf.hpp>

#include <memory>
#include <utility>

namespace vw::client {

/// All people with pictures as large as the player wants them. Others are read on another thread,
/// and until then the old ones stay.
class ChosenPeople {
public:
    ChosenPeople(id<MTLDevice> device, id<MTLLibrary> library, const PictureLibrary::Source& source)
        : device_(device),
          library_(library),
          source_(source),
          now_(std::make_unique<PeopleShelf>(device, library, source)) {}

    /// Once for each picture, before anything else. Returns true when models of before are gone.
    bool choose(NSUInteger largest) {
        const bool is_new = next_ && next_->has_finished();
        if (is_new) {
            now_ = std::move(next_);
        }
        if (source_.largest != largest && now_->has_finished() && !next_) {
            source_.largest = largest;
            // Nobody undresses for a moment.
            source_.brings_all_clothes = source_.brings_all_clothes || now_->has_read_clothes();
            next_ = std::make_unique<PeopleShelf>(device_, library_, source_);
        }
        return is_new;
    }

    /// False while some are still being read.
    [[nodiscard]] bool has_finished() const {
        return now_->has_finished() && (!next_ || next_->has_finished());
    }
    [[nodiscard]] const PeopleShelf& operator*() const { return *now_; }
    [[nodiscard]] const PeopleShelf* operator->() const { return now_.get(); }

private:
    id<MTLDevice> device_;
    id<MTLLibrary> library_;
    PictureLibrary::Source source_;
    std::unique_ptr<PeopleShelf> now_;
    std::unique_ptr<PeopleShelf> next_;
};

}  // namespace vw::client
