#include "PackDesk.hpp"

#include <VWScanCore/Pack/PlaceBoard.hpp>

#include <algorithm>
#include <cmath>

namespace vw::scan {
namespace {

std::uint16_t share_of(std::uint32_t points, std::uint32_t side) {
    return static_cast<std::uint16_t>(std::lround(65535.0 * points / side));
}

ModelPack::Place place_of(const PictureSpot& spot, std::size_t first_page, std::uint32_t side) {
    ModelPack::Place place{.page = static_cast<std::uint16_t>(first_page + spot.page)};
    if (!spot.is_whole) {
        place.corner = {share_of(spot.x + spot.edge_x(), side), share_of(spot.y + spot.edge_y(), side)};
        place.size = {share_of(spot.width - 2 * spot.edge_x(), side), share_of(spot.height - 2 * spot.edge_y(), side)};
    }
    return place;
}

}  // namespace

std::size_t PackDesk::add(const Pixels& picture, PictureKind kind, const PictureUse& use) {
    const Order order{&picture, kind, use.cut, use.wish_for(picture)};
    const auto known = std::ranges::find(orders_, order);
    if (known != orders_.end()) {
        return static_cast<std::size_t>(known - orders_.begin());
    }
    orders_.push_back(order);
    return orders_.size() - 1;
}

PackDesk::Painted PackDesk::paint() const {
    Painted made;
    made.places.resize(orders_.size());
    double used = 0;
    double all = 0;
    for (const bool is_color : {true, false}) {
        std::vector<std::size_t> numbers;
        std::vector<PictureWish> wishes;
        for (std::size_t i = 0; i < orders_.size(); ++i) {
            if ((orders_[i].kind == PictureKind::kColor) == is_color) {
                numbers.push_back(i);
                wishes.push_back(orders_[i].wish);
            }
        }
        const auto layout = PlaceBoard::lay_out(wishes);
        const auto first_page = made.pages.size();
        for (std::size_t number = 0; number < layout.pages.size(); ++number) {
            PackPage page{layout.pages[number], is_color};
            for (std::size_t i = 0; i < numbers.size(); ++i) {
                const auto& order = orders_[numbers[i]];
                if (layout.spots[i].page == number) {
                    page.paint(*order.picture, order.kind, order.cut, layout.spots[i]);
                    made.places[numbers[i]] = place_of(layout.spots[i], first_page, layout.pages[number]);
                }
            }
            made.pages.push_back({is_color, page.sizes()});
        }
        used += layout.used_share() * static_cast<double>(layout.area());
        all += static_cast<double>(layout.area());
    }
    made.used_share = all > 0 ? used / all : 0;
    return made;
}

}  // namespace vw::scan
