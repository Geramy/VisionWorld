#include <VWClient/Import/ImportEnd.hpp>

#include <VWShared/Text/PlainText.hpp>

#include <chrono>
#include <utility>

namespace vw::client {
namespace {

/// As VWLand's Name has it, which refuses what is longer.
std::string name_for(const std::string& wanted) {
    constexpr std::size_t kMostBytes = 64;
    auto name = PlainText::shortened(wanted, PlainText::Lines::One, kMostBytes);
    return name.empty() ? "Thing" : name;
}

}  // namespace

std::shared_ptr<ImportEnd> ImportEnd::make(std::shared_ptr<const scan::Model> source,
                                           const PreviewLink::Report& seen, dispatch_queue_t queue) {
    const std::shared_ptr<ImportEnd> end{new ImportEnd{std::move(source), seen, queue}};
    end->pack();
    return end;
}

void ImportEnd::pack() {
    packed_.reset();
    const auto source = source_;
    const auto seen = seen_;
    const auto self = weak_from_this();
    dispatch_async(queue_, ^{
        if (self.expired()) {
            return;
        }
        auto packed = std::make_shared<PackedImport>(PackedImport::make(*source, seen));
        dispatch_async(dispatch_get_main_queue(), ^{
            if (const auto end = self.lock()) {
                end->take(std::move(*packed));
            }
        });
    });
}

void ImportEnd::take(PackedImport packed) {
    packed_ = std::move(packed);
    refusal_ = packed_->problem;
    if (state_ == State::Packing) {
        send();
    }
}

void ImportEnd::begin(Receiver receiver) {
    if (state_ != State::Waiting) {
        return;
    }
    receiver_ = std::move(receiver);
    refusal_.clear();
    state_ = State::Packing;
    if (packed_) {
        send();
    }
}

void ImportEnd::send() {
    if (!packed_->is_for(seen_)) {
        pack();
        return;
    }
    if (!packed_->problem.empty()) {
        refusal_ = packed_->problem;
        state_ = State::Waiting;
        return;
    }
    finish_.emplace(ImportFinish::Wanted{packed_->files, packed_->form, name_for(receiver_.name)}, receiver_.files,
                    receiver_.inventory);
    state_ = State::Sending;
}

void ImportEnd::stop() {
    finish_.reset();
    state_ = State::Waiting;
}

void ImportEnd::tend(const PreviewLink::Report& seen) {
    if (state_ == State::Waiting && packed_ && !packed_->is_for(seen) && packed_->is_for(seen_)) {
        // Maybe it is right now. Nobody knows before it is packed again.
        refusal_.clear();
    }
    seen_ = seen;
    if (state_ != State::Sending) {
        return;
    }
    finish_->tend(std::chrono::steady_clock::now());
    if (finish_->is_done()) {
        state_ = State::Done;
    } else if (!finish_->problem().empty()) {
        refusal_ = finish_->problem();
        stop();
    }
}

}  // namespace vw::client
