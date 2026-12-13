#pragma once

#include <VWClientCore/Files/FileLink.hpp>
#include <VWClientCore/Import/PreviewLink.hpp>
#include <VWScanCore/Model/Model.hpp>
#include <VWShared/Things/ModelForm.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace vw::client {

/// A file as the world would keep it: turned and sized as the player sees it, with its pictures
/// on shared pages.
struct PackedImport {
    /// That of the model comes last.
    std::vector<FileLink::Sending> files;
    things::ModelForm form{};
    /// Why the world could not keep it, for the player, in English. Empty when it can.
    std::string problem{};
    /// What it was made for.
    float scale = 1.0F;
    bool is_tipped = false;

    /// May take some seconds, so not on a thread that draws.
    [[nodiscard]] static PackedImport make(const scan::Model& source, const PreviewLink::Report& seen);
    [[nodiscard]] bool is_for(const PreviewLink::Report& seen) const {
        return scale == seen.scale && is_tipped == seen.is_tipped;
    }
    /// Of all its files.
    [[nodiscard]] std::size_t bytes() const;
};

}  // namespace vw::client
