#include <VWScanCore/Size/UpDirection.hpp>

#include <algorithm>
#include <cmath>

namespace vw::scan {
namespace {

using avatar::Vector3;

/// Of the turns between the pictures, as a share of a full circle of pictures.
constexpr float kLeastCertainty = 0.02F;

float dot(const Vector3& a, const Vector3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 cross(const Vector3& a, const Vector3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

/// The zero vector stays what it is.
Vector3 with_length_one(const Vector3& v) {
    const float length = std::sqrt(dot(v, v));
    return length > 0.0F ? v * (1.0F / length) : v;
}

}  // namespace

std::optional<Vector3> find_up(std::span<const PicturePair> pairs) {
    // The planes through each two lens lines share one upright, which every two lines that
    // are not parallel show. Longer products come from better angles and count for more.
    Vector3 pictures_up;
    for (const PicturePair& pair : pairs) {
        pictures_up = pictures_up + with_length_one(pair.picture_up);
    }
    Vector3 sum;
    for (std::size_t i = 0; i < pairs.size(); ++i) {
        const Vector3 one = with_length_one(pairs[i].right - pairs[i].left);
        for (std::size_t j = i + 1; j < pairs.size(); ++j) {
            const Vector3 upright = cross(one, with_length_one(pairs[j].right - pairs[j].left));
            sum = sum + upright * (dot(upright, pictures_up) < 0.0F ? -1.0F : 1.0F);
        }
    }
    const auto count = static_cast<float>(pairs.size());
    const float certainty = std::sqrt(dot(sum, sum)) / std::max(1.0F, count * (count - 1.0F) / 2.0F);
    if (!(certainty > kLeastCertainty)) {
        return std::nullopt;
    }
    return with_length_one(sum);
}

}  // namespace vw::scan
