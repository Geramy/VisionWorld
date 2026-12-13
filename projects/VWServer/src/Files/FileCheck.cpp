#include <VWServer/Files/FileCheck.hpp>

#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWShared/Avatar/SkinFile.hpp>

namespace vw::server {
namespace {

constexpr std::uint32_t kSmallestPage = 128;
constexpr std::uint32_t kLargestPage = 1024;

}  // namespace

bool FileCheck::is_page(ByteView content) {
    for (auto side = kSmallestPage; side <= kLargestPage; side *= 2) {
        if (content.size() == scan::ModelFile::page_bytes(side)) {
            return true;
        }
    }
    return content.size() == scan::ModelFile::fine_page_bytes(scan::ModelFile::kFineSide);
}

std::optional<things::ModelFacts> FileCheck::model_in(ByteView content) {
    const auto file = scan::ModelFile::read(content);
    auto facts = file ? std::optional{file->facts(content)} : std::nullopt;
    return facts && facts->form.is_valid() ? std::move(facts) : std::nullopt;
}

std::optional<things::ModelFacts> FileCheck::skin_in(ByteView content) {
    const auto skin = avatar::SkinFile::from_bytes(content);
    if (!skin || content.size() != avatar::SkinFile::kBytes || skin->layout != avatar::SkinFile::kLayout) {
        return std::nullopt;
    }
    const auto usual = static_cast<std::uint32_t>(scan::ModelFile::page_bytes(kLargestPage));
    const auto fine = static_cast<std::uint32_t>(scan::ModelFile::fine_page_bytes(scan::ModelFile::kFineSide));
    things::ModelFacts facts{.form = {.file = Sha256::of(content), .bytes = avatar::SkinFile::kBytes},
                             .pages = {{skin->face, usual}, {skin->head, usual}, {skin->body, usual}},
                             .kind = things::ModelKind::Skin};
    if (skin->fine_face && skin->fine_body) {
        facts.pages.push_back({*skin->fine_face, fine});
        facts.pages.push_back({*skin->fine_body, fine});
    }
    return facts;
}

}  // namespace vw::server
