#include <VWFrameTimes/Heavy/HeavyTown.hpp>

#include <VWClient/Performance/RouteTown.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>
#include <VWFrameTimes/Models/SampleModel.hpp>
#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWShared/Avatar/SkinFile.hpp>

#include <cmath>
#include <utility>

namespace vw::frame_times {
namespace {

constexpr std::uint32_t kPageSide = 1024;

}  // namespace

HeavyTown::HeavyTown() {
    const auto ground = [](float x, float z) { return client::PreviewTerrain::surface_at(x, z).position.y; };
    plain_ = client::RouteTown::around(client::RouteTown::scene(), ground, 0.0F, 0.0F, kSeenMetres);
    std::vector<things::ModelForm> models;
    for (std::size_t i = 0; i < kModels; ++i) {
        models.push_back(make_model(i));
    }
    for (const auto& [square, plain] : plain_.squares) {
        auto things = *plain;
        for (auto& thing : things) {
            const auto number = static_cast<std::uint64_t>(thing.id);
            // Every second ball of the first two rows.
            if (number % 100 < 20 && number % 2 == 0) {
                things::ThingForm form{.model = models[number / 2 % kModels]};
                form.size = things::fitted(form, thing.form.size);
                thing.form = form;
            }
        }
        with_models_.squares[square] = std::make_shared<const std::vector<things::Thing>>(std::move(things));
    }
    for (std::size_t i = 0; i < kSkins; ++i) {
        looks_.push_back(make_look(i));
    }
}

things::ModelForm HeavyTown::make_model(std::size_t number) {
    const SampleModel::Wishes wishes{.triangles = 800 + number * 60, .versions = 3, .materials = 2, .pages = 1, .has_slopes = true};
    auto pack = SampleModel::pack_of(wishes);
    std::vector<Sha256::Digest> names;
    for (auto& page : pack.pages) {
        // Only their size is written into the file.
        page.sizes.front().width = page.sizes.front().height = kPageSide;
        const auto color = page.is_color ? 0x30'40'50U * (1U + static_cast<std::uint32_t>(number) % 3U) + static_cast<std::uint32_t>(number)
                                         : 0x80'80'80U + static_cast<std::uint32_t>(number);
        names.push_back(files_.add_page(scan::ModelFile::page_bytes(kPageSide), color));
    }
    auto bytes = scan::ModelFile::write(SampleModel::model_of(wishes), pack, names);
    const auto form = scan::ModelFile::read(bytes).value().facts(bytes).form;
    files_.add(std::move(bytes));
    return form;
}

std::shared_ptr<const avatar::AvatarLook> HeavyTown::make_look(std::size_t number) {
    const auto color = 0x90'60'40U + static_cast<std::uint32_t>(number) * 0x01'01'01U;
    const auto usual = [&](std::uint32_t part) {
        return files_.add_page(scan::ModelFile::page_bytes(scan::ModelFile::kFineSide / 2), color + part);
    };
    const auto fine = [&](std::uint32_t part) {
        return files_.add_page(scan::ModelFile::fine_page_bytes(scan::ModelFile::kFineSide), color + part);
    };
    const avatar::SkinFile skin{.face = usual(0), .head = usual(1), .body = usual(2), .fine_face = fine(3), .fine_body = fine(4)};
    avatar::AvatarLook look;
    look.set_painted_skin(files_.add(skin.to_bytes()));
    return std::make_shared<const avatar::AvatarLook>(look);
}

}  // namespace vw::frame_times
