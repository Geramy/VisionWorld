#include <VWClientCore/Import/ImportFinish.hpp>

#include <VWClientCore/Inventory/InventoryWords.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>

#include <utility>

namespace vw::client {

ImportFinish::ImportFinish(Wanted wanted, std::shared_ptr<FileLink> link, std::shared_ptr<InventoryLink> inventory)
    : form_(wanted.form),
      name_(std::move(wanted.name)),
      inventory_(std::move(inventory)),
      upload_(std::move(link), std::move(wanted.files)) {}

void ImportFinish::tend(TimePoint now) {
    if (is_done_ || !problem_.empty()) {
        return;
    }
    if (wish_) {
        if (const auto outcome = inventory_->take_outcome(*wish_)) {
            is_done_ = outcome->is_done();
            problem_ = is_done_ ? std::string{} : std::string{InventoryWords::about(*outcome)};
        }
        return;
    }
    upload_.tend(now);
    if (upload_.end()) {
        problem_ = ImportUpload::words_for(*upload_.end());
    } else if (upload_.is_done()) {
        wish_ = inventory_->wish(inventory::KeepItem{inventory::HomeFolders::kThings, inventory::EntryKind::Thing,
                                                     name_, packets::ModelWire::bytes_of(form_)});
    }
}

}  // namespace vw::client
