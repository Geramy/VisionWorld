#include <VWClient/Models/ImportedSkins.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Models/WorldCache.hpp>
#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWShared/Avatar/SkinFile.hpp>

#include <cstdint>
#include <exception>
#include <format>

namespace vw::client {

bool ImportedSkins::has_folder() {
    if (files_ == nullptr && !cannot_keep_) {
        try {
            files_ = std::make_unique<KeptFiles>(link_, WorldCache::folder("Skins"), WorldCache::free_for_others());
        } catch (const std::exception& error) {
            StartupLog::write(std::format("Painted skins cannot be kept: {}", error.what()));
            cannot_keep_ = true;
        }
    }
    return files_ != nullptr;
}

ByteBuffer ImportedSkins::page(const Sha256::Digest& name, std::size_t size, TimePoint now) {
    const auto content = files_->find({name, static_cast<std::uint32_t>(size)}, now);
    return content && content->size() == size ? *content : ByteBuffer{};
}

std::optional<SkinPages> ImportedSkins::find(const Sha256::Digest& name, TimePoint now) {
    const std::scoped_lock lock{mutex_};
    if (!has_folder()) {
        return std::nullopt;
    }
    files_->tend(now);
    const auto file = avatar::SkinFile::from_bytes(page(name, avatar::SkinFile::kBytes, now));
    if (!file || file->layout != avatar::SkinFile::kLayout) {
        return std::nullopt;
    }
    const auto usual = scan::ModelFile::page_bytes(scan::ModelFile::kFineSide / 2);
    const auto fine = scan::ModelFile::fine_page_bytes(scan::ModelFile::kFineSide);
    SkinPages pages{.face = page(file->face, usual, now),
                    .head = page(file->head, usual, now),
                    .body = page(file->body, usual, now),
                    .fine_face = {},
                    .fine_body = {}};
    if (file->fine_face && file->fine_body) {
        pages.fine_face = page(*file->fine_face, fine, now);
        pages.fine_body = page(*file->fine_body, fine, now);
    }
    const bool is_waiting = pages.face.empty() || pages.head.empty() || pages.body.empty() ||
                            (file->fine_face && (pages.fine_face.empty() || pages.fine_body.empty()));
    return is_waiting ? std::nullopt : std::optional{std::move(pages)};
}

}  // namespace vw::client
