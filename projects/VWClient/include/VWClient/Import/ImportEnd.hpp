#pragma once

#include <VWClient/Import/PackedImport.hpp>
#include <VWClientCore/Import/ImportFinish.hpp>

#import <Foundation/Foundation.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace vw::client {

/// What comes after the player has looked at a file: it is packed, so that they know how large
/// it is, and once they want it in the world it goes there. For the main thread.
class ImportEnd : public std::enable_shared_from_this<ImportEnd> {
public:
    enum class State { Waiting, Packing, Sending, Done };

    /// Packs it on `queue`. What it looks like at first is packed at once.
    [[nodiscard]] static std::shared_ptr<ImportEnd> make(std::shared_ptr<const scan::Model> source,
                                                         const PreviewLink::Report& seen, dispatch_queue_t queue);

    /// Who gets it.
    struct Receiver {
        std::shared_ptr<FileLink> files;
        std::shared_ptr<InventoryLink> inventory;
        std::string name;
    };

    /// As the player sees it now.
    void begin(Receiver receiver);
    /// Not yet after all.
    void stop();
    /// Call it a few times a second.
    void tend(const PreviewLink::Report& seen);

    [[nodiscard]] State state() const { return state_; }
    /// What the world would keep, in bytes. 0 while nobody knows.
    [[nodiscard]] std::size_t bytes() const { return packed_ ? packed_->bytes() : 0; }
    /// Why it cannot be imported, or why that did not work. Mostly empty.
    [[nodiscard]] const std::string& refusal() const { return refusal_; }
    [[nodiscard]] float share() const { return finish_ ? finish_->share() : 0.0F; }
    /// Once something is packed.
    [[nodiscard]] const things::ModelForm& form() const { return packed_->form; }

private:
    ImportEnd(std::shared_ptr<const scan::Model> source, const PreviewLink::Report& seen, dispatch_queue_t queue)
        : source_(std::move(source)), seen_(seen), queue_(queue) {}

    void pack();
    void take(PackedImport packed);
    void send();

    std::shared_ptr<const scan::Model> source_;
    PreviewLink::Report seen_;
    dispatch_queue_t queue_;
    State state_ = State::Waiting;
    Receiver receiver_;
    /// Empty while it is being made.
    std::optional<PackedImport> packed_;
    std::optional<ImportFinish> finish_;
    std::string refusal_;
};

}  // namespace vw::client
