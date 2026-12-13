#pragma once

#include <VWClientCore/Import/ImportUpload.hpp>
#include <VWClientCore/Inventory/InventoryLink.hpp>
#include <VWShared/Things/ModelForm.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace vw::client {

/// The end of an import: its files go into the world, and then it lies in the player's
/// inventory. Without an end it leaves nothing there.
class ImportFinish {
public:
    struct Wanted {
        /// That of the model comes last.
        std::vector<FileLink::Sending> files;
        things::ModelForm form{};
        std::string name;
    };

    ImportFinish(Wanted wanted, std::shared_ptr<FileLink> link, std::shared_ptr<InventoryLink> inventory);

    /// Call it a few times a second.
    void tend(TimePoint now);

    [[nodiscard]] bool is_done() const { return is_done_; }
    /// Why it cannot be imported, for the player, in English. Empty while nothing is wrong.
    [[nodiscard]] const std::string& problem() const { return problem_; }
    /// How much of it has left, from 0 to 1.
    [[nodiscard]] float share() const { return upload_.share(); }
    [[nodiscard]] const things::ModelForm& form() const { return form_; }

private:
    things::ModelForm form_;
    std::string name_;
    std::shared_ptr<InventoryLink> inventory_;
    ImportUpload upload_;
    /// Once all files are there.
    std::optional<std::uint64_t> wish_;
    std::string problem_;
    bool is_done_ = false;
};

}  // namespace vw::client
