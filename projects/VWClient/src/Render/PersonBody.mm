#include <VWClient/Render/PersonBody.hpp>

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClient/Render/Upload.hpp>

#include <utility>

namespace vw::client {

static_assert(sizeof(PersonFile::Point) == sizeof(VWPersonPoint));

PersonBody::PersonBody(id<MTLDevice> device, const BodyShape& shape, const avatar::Vector3& low,
                       const avatar::Vector3& size, float move_size,
                       const std::vector<PersonFile::Point>& points, std::shared_ptr<const WornThings> worn)
    : shape_(shape),
      low_{low.x, low.y, low.z},
      size_{size.x, size.y, size.z},
      move_size_(move_size),
      point_count_(worn == nullptr ? points.size() : worn->person_points),
      points_(upload(device, points, @"People: points")),
      worn_(std::move(worn)) {}

avatar::Vector3 PersonBody::top() const {
    const auto& head = shape_.place(avatar::Bone::Head);
    return {head.x, low_.y + size_.y, head.z};
}

void PersonBody::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setVertexBuffer:points_ offset:0 atIndex:VWPeopleBufferPoints];
}

}  // namespace vw::client
