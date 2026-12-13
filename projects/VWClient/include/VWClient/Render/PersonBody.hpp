#pragma once

#include <VWClient/Render/WornThings.hpp>
#include <VWClientCore/Body/BodyShape.hpp>
#include <VWClientCore/Body/PersonFile.hpp>

#import <Metal/Metal.h>

#include <simd/simd.h>

#include <memory>
#include <vector>

namespace vw::client {

/// How somebody is built: where the joints are, and all points of skin, hair and cloth.
/// People of one look share one, apart from those who changed theirs. Never changes, so
/// it can be made on any thread and handed over.
class PersonBody {
public:
    /// `points` are those of PersonFile::points(), in the same order but in other places.
    /// `low`, `size` and `move_size` mean the same as there, for this body. With `worn` they are
    /// those of JoinedBody.
    PersonBody(id<MTLDevice> device, const BodyShape& shape, const avatar::Vector3& low,
               const avatar::Vector3& size, float move_size, const std::vector<PersonFile::Point>& points,
               std::shared_ptr<const WornThings> worn = nullptr);

    [[nodiscard]] const BodyShape& shape() const { return shape_; }
    [[nodiscard]] simd_float3 low() const { return low_; }
    [[nodiscard]] simd_float3 size() const { return size_; }
    [[nodiscard]] float move_size() const { return move_size_; }
    /// The highest point of the hair above the head, in the rest pose.
    [[nodiscard]] avatar::Vector3 top() const;
    /// Without those of things.
    [[nodiscard]] std::size_t point_count() const { return point_count_; }
    /// Null for someone who wears nothing on a point of the body.
    [[nodiscard]] const WornThings* worn() const { return worn_.get(); }

    [[nodiscard]] id<MTLBuffer> points() const { return points_; }

    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    BodyShape shape_;
    simd_float3 low_;
    simd_float3 size_;
    float move_size_;
    std::size_t point_count_;
    id<MTLBuffer> points_;
    std::shared_ptr<const WornThings> worn_;
};

}  // namespace vw::client
