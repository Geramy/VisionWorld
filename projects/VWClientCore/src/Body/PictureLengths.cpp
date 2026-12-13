#include <VWClientCore/Body/PictureLengths.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <cmath>
#include <span>

namespace vw::client {
namespace {

/// Over all triangles of a surface, each as much as its area counts.
struct Sums {
    float area = 0.0F;
    float along_u = 0.0F;
    float along_v = 0.0F;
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

PictureLengths::PictureLengths(const PersonFile& file) : metres_(file.surfaces().size()) {
    std::vector<Sums> sums(metres_.size());
    const auto& level = file.levels().front();
    const auto points = std::span{file.points()}.subspan(level.points.first, level.points.count);
    for (const auto& range : {level.solid, level.cut, level.soft}) {
        const auto corners = std::span{file.indices()}.subspan(range.first, range.count);
        for (std::size_t i = 0; i + 2 < corners.size(); i += 3) {
            const auto& a = points[corners[i]];
            const auto& b = points[corners[i + 1]];
            const auto& c = points[corners[i + 2]];
            const auto to_b = edge(a, b, file.size());
            const auto to_c = edge(a, c, file.size());
            const auto b_u = picture_edge(a, b, 0), b_v = picture_edge(a, b, 1);
            const auto c_u = picture_edge(a, c, 0), c_v = picture_edge(a, c, 1);
            const auto on_picture = std::abs(b_u * c_v - b_v * c_u);
            if (on_picture > 0.0F) {
                const auto area = body::length(body::cross(to_b, to_c));
                auto& sum = sums[a.surface];
                sum.area += area;
                sum.along_u += area * body::length(to_b * c_v - to_c * b_v) / on_picture;
                sum.along_v += area * body::length(to_c * b_u - to_b * c_u) / on_picture;
            }
        }
    }
    for (std::size_t i = 0; i < sums.size(); ++i) {
        if (sums[i].area > 0.0F) {
            metres_[i] = {sums[i].along_u / sums[i].area, sums[i].along_v / sums[i].area};
        }
    }
}

}  // namespace vw::client
