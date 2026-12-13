#include <VWServer/Files/FileCheck.hpp>

#include <VWScanCore/Pack/ModelFile.hpp>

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

}  // namespace vw::server
