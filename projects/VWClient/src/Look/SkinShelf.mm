#include <VWClient/Look/SkinShelf.hpp>

#include <VWClient/Look/SavedLook.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <limits>
#include <memory>
#include <system_error>
#include <vector>

namespace vw::client {
namespace {

std::filesystem::path folder() {
    NSString* support =
        NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject;
    return std::filesystem::path{support.fileSystemRepresentation} / "Skins";
}

}  // namespace

SkinShelf* SkinShelf::of_this_device() {
    static const auto shelf = [] {
        try {
            auto made = std::unique_ptr<SkinShelf>{new SkinShelf{folder()}};
            const auto saved = SavedLook::read().look;
            made->forget_all_but(saved == nullptr ? std::nullopt : saved->painted_skin());
            return made;
        } catch (const std::system_error& error) {
            NSLog(@"There is no folder for skins: %s", error.what());
            return std::unique_ptr<SkinShelf>{};
        }
    }();
    return shelf.get();
}

SkinShelf::SkinShelf(const std::filesystem::path& folder) : shelf_(folder, std::numeric_limits<std::uint64_t>::max()) {}

std::optional<Sha256::Digest> SkinShelf::keep(const SkinPages& pages) {
    const auto kept = [&](const ByteBuffer& content) {
        return shelf_.keep(content) == files::Keeping::Kept ? std::optional{Sha256::of(content)} : std::nullopt;
    };
    const auto face = kept(pages.face);
    const auto head = kept(pages.head);
    const auto body = kept(pages.body);
    if (!face || !head || !body) {
        return std::nullopt;
    }
    avatar::SkinFile file{.face = *face, .head = *head, .body = *body, .fine_face = {}, .fine_body = {}};
    if (!pages.fine_face.empty()) {
        file.fine_face = kept(pages.fine_face);
        file.fine_body = kept(pages.fine_body);
        if (!file.fine_face || !file.fine_body) {
            return std::nullopt;
        }
    }
    return kept(file.to_bytes());
}

std::optional<SkinPages> SkinShelf::read(const Sha256::Digest& name) {
    const auto bytes = shelf_.read(name);
    const auto file = bytes ? avatar::SkinFile::from_bytes(*bytes) : std::nullopt;
    if (!file || file->layout != avatar::SkinFile::kLayout) {
        return std::nullopt;
    }
    auto face = shelf_.read(file->face);
    auto head = shelf_.read(file->head);
    auto body = shelf_.read(file->body);
    if (!face || !head || !body) {
        return std::nullopt;
    }
    SkinPages pages{.face = std::move(*face), .head = std::move(*head), .body = std::move(*body), .fine_face = {},
                    .fine_body = {}};
    auto fine_face = file->fine_face ? shelf_.read(*file->fine_face) : std::nullopt;
    auto fine_body = file->fine_body ? shelf_.read(*file->fine_body) : std::nullopt;
    if (fine_face && fine_body) {
        pages.fine_face = std::move(*fine_face);
        pages.fine_body = std::move(*fine_body);
    }
    return pages;
}

std::vector<FileLink::Sending> SkinShelf::files_of(const Sha256::Digest& name) {
    const auto bytes = shelf_.read(name);
    const auto file = bytes ? avatar::SkinFile::from_bytes(*bytes) : std::nullopt;
    if (!file) {
        return {};
    }
    std::vector<FileLink::Sending> files;
    for (const auto& page : file->pages()) {
        auto content = shelf_.read(page);
        if (!content) {
            return {};
        }
        files.push_back({page, files::FileKind::Page, std::make_shared<const ByteBuffer>(*std::move(content))});
    }
    files.push_back({name, files::FileKind::Skin, std::make_shared<const ByteBuffer>(*bytes)});
    return files;
}

void SkinShelf::forget_all_but(const std::optional<Sha256::Digest>& name) {
    std::vector<Sha256::Digest> kept;
    if (name) {
        const auto bytes = shelf_.read(*name);
        if (const auto file = bytes ? avatar::SkinFile::from_bytes(*bytes) : std::nullopt) {
            kept = file->pages();
        }
        kept.push_back(*name);
    }
    for (const auto& hash : shelf_.untouched_since(files::ShelfList::Time::max())) {
        if (std::ranges::find(kept, hash) == kept.end()) {
            shelf_.remove(hash);
        }
    }
}

}  // namespace vw::client
