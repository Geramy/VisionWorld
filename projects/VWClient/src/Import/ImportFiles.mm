#include <VWClient/Import/ImportFiles.hpp>

#include <VWClient/Models/ModelPicture.hpp>
#include <VWClient/Models/PageBlocks.hpp>
#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWScanCore/Pack/PackMaker.hpp>

#include <algorithm>
#include <numeric>
#include <set>

namespace vw::client {
namespace {

/// The system gives colours times how solid they are, the pack wants them alone.
void make_plain(scan::Pixels& pixels) {
    for (auto& point : pixels.points) {
        for (std::size_t i = 0; i < 3 && point[3] > 0 && point[3] < 255; ++i) {
            point[i] = static_cast<std::uint8_t>(std::min(255, (point[i] * 255 + point[3] / 2) / point[3]));
        }
    }
}

std::vector<scan::Pixels> unpacked(const scan::Model& model) {
    // A page is no larger than 1024, and twice that is enough to make one from.
    constexpr std::size_t kLongestSide = 2048;
    std::set<std::uint32_t> colors;
    for (const auto& material : model.materials) {
        if (material.color_picture) {
            colors.insert(*material.color_picture);
        }
    }
    std::vector<scan::Pixels> pictures;
    for (std::uint32_t i = 0; i < model.pictures.size(); ++i) {
        pictures.push_back(ModelPicture::unpack(model.pictures[i], colors.contains(i), kLongestSide));
        make_plain(pictures.back());
    }
    return pictures;
}

ImportFiles::File named(ByteBuffer bytes) {
    const auto name = Sha256::of(bytes);
    return {name, std::move(bytes)};
}

}  // namespace

ImportFiles ImportFiles::make(scan::Model model) {
    const auto pack = scan::PackMaker::make(model, unpacked(model));
    ImportFiles files;
    files.used_share = pack.used_share;
    std::vector<Sha256::Digest> names;
    for (const auto& page : pack.pages) {
        auto file = named(PageBlocks::packed(page.sizes));
        if (file.bytes.empty()) {
            return {};
        }
        names.push_back(file.name);
        if (std::ranges::find(files.pages, file.name, &File::name) == files.pages.end()) {
            files.pages.push_back(std::move(file));
        }
    }
    files.model = named(scan::ModelFile::write(model, pack, names));
    return files;
}

std::size_t ImportFiles::bytes() const {
    return std::accumulate(pages.begin(), pages.end(), model.bytes.size(),
                           [](std::size_t sum, const File& file) { return sum + file.bytes.size(); });
}

}  // namespace vw::client
