#include <VWShared/Things/ThingForm.hpp>

#include <algorithm>

namespace vw::things {

ThingSize fitted(Shape shape, const ThingSize& wanted) {
    const auto clamped = [](std::int32_t side) {
        return std::clamp(side, ThingSize::kSmallest, ThingSize::kLargest);
    };
    ThingSize size{clamped(wanted.x), clamped(wanted.y), clamped(wanted.z)};
    switch (shape) {
        case Shape::Box:
        case Shape::Ramp:
            break;
        case Shape::Ball:
            size = ThingSize::cube(std::max({size.x, size.y, size.z}));
            break;
        case Shape::Cylinder:
        case Shape::Cone:
            size.x = size.z = std::max(size.x, size.z);
            break;
    }
    return size;
}

bool ThingForm::is_valid() const {
    return facts_of(shape) != nullptr && facts_of(material) != nullptr && color <= kWhite &&
           size.is_valid() && fitted(shape, size) == size;
}

float ThingForm::kilograms() const {
    const auto metres = size.metres();
    return metres.x * metres.y * metres.z * facts_of(shape)->filled * facts_of(material)->density;
}

}  // namespace vw::things
