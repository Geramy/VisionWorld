#pragma once

#include <VWClient/Look/SkinPages.hpp>
#include <VWClientCore/Files/KeptFiles.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <memory>
#include <mutex>
#include <optional>

namespace vw::client {

/// The painted skins of others: from the disk, or from the server when they are seen for the
/// first time. Any thread may ask that can wait for the disk.
class ImportedSkins {
public:
    explicit ImportedSkins(std::shared_ptr<FileLink> files) : link_(std::move(files)) {}

    /// Empty while it is on its way, and for a skin that this app does not know how to wear.
    /// Then ask again later.
    [[nodiscard]] std::optional<SkinPages> find(const Sha256::Digest& name, TimePoint now);

private:
    [[nodiscard]] bool has_folder();
    /// Empty while it is on its way.
    [[nodiscard]] ByteBuffer page(const Sha256::Digest& name, std::size_t size, TimePoint now);

    std::shared_ptr<FileLink> link_;
    std::mutex mutex_;
    std::unique_ptr<KeptFiles> files_;
    bool cannot_keep_ = false;
};

}  // namespace vw::client
