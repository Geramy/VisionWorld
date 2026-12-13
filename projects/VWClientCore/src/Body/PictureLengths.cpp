#include <VWClientCore/Body/PictureLengths.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <cmath>
#include <span>

namespace vw::client {
namespace {

struct Areas {
    float on_person = 0.0F;
    float on_picture = 0.0F;
};

avatar::Vector3 edge(const PersonFile::Point& from, const PersonFile::Point& to, const avatar::Vector3& size) {
    const auto along = [&](std::size_t i, float metres) {
        return (static_cast<float>(to.place[i]) - static_cast<float>(from.place[i])) / 65535.0F * metres;
    };
    return {along(0, size.x), along(1, size.y), along(2, size.z)};
}

float picture_edge(const PersonFile::Point& from, const PersonFile::Point& to, std::size_t i) {
    return (static_cast<float>(to.uv[i]) - static_cast<float>(from.uv[i])) / 65535.0F;
}

}  // namespace

PictureLengths::PictureLengths(const PersonFile& file) : metres_(file.surfaces().size(), 1.0F) {
    std::vector<Areas> areas(metres_.size());
    const auto& level = file.levels().front();
    const auto points = std::span{file.points()}.subspan(level.points.first, level.points.count);
    for (const auto& range : {level.solid, level.cut, level.soft}) {
        const auto corners = std::span{file.indices()}.subspan(range.first, range.count);
        for (std::size_t i = 0; i + 2 < corners.size(); i += 3) {
            const auto& a = points[corners[i]];
            const auto& b = points[corners[i + 1]];
            const auto& c = points[corners[i + 2]];
            auto& sums = areas[a.surface];
            const auto way = body::cross(edge(a, b, file.size()), edge(a, c, file.size()));
            sums.on_person += body::length(way);
            sums.on_picture += std::abs(picture_edge(a, b, 0) * picture_edge(a, c, 1) -
                                        picture_edge(a, b, 1) * picture_edge(a, c, 0));
        }
    }
    for (std::size_t i = 0; i < areas.size(); ++i) {
        if (areas[i].on_person > 0.0F && areas[i].on_picture > 0.0F) {
            metres_[i] = std::sqrt(areas[i].on_person / areas[i].on_picture);
        }
    }
}

}  // namespace vw::client
