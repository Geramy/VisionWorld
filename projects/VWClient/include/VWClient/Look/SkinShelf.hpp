#pragma once

#include <VWClient/Look/SkinPages.hpp>
#include <VWClientCore/Files/FileLink.hpp>
#include <VWFiles/Shelf/DiskShelf.hpp>
#include <VWShared/Avatar/SkinFile.hpp>

#include <filesystem>
#include <optional>
#include <vector>

namespace vw::client {

/// The skins that the player painted, on the disk of this device. Files are named by their
/// content, as those that people import. Any thread may use it.
class SkinShelf {
public:
    /// Null when the disk cannot be used.
    static SkinShelf* of_this_device();

    /// The name of its SkinFile. Empty when the disk is full.
    [[nodiscard]] std::optional<Sha256::Digest> keep(const SkinPages& pages);
    /// Empty when it is not there, or comes from a later app that cuts skins in another way.
    [[nodiscard]] std::optional<SkinPages> read(const Sha256::Digest& name);

    /// All its files, the SkinFile last, to bring it into the world. Empty when one is missing.
    [[nodiscard]] std::vector<FileLink::Sending> files_of(const Sha256::Digest& name);

private:
    explicit SkinShelf(const std::filesystem::path& folder);

    /// What was tried on and not saved by the time that the app started again.
    void forget_all_but(const std::optional<Sha256::Digest>& name);

    files::DiskShelf shelf_;
};

}  // namespace vw::client
