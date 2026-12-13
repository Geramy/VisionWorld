#include <VWShared/Things/ThingForm.hpp>

#include <algorithm>
#include <cmath>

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

ThingSize fitted(const ThingForm& form, const ThingSize& wanted) {
    return form.model ? form.model->scaled_to(std::max({wanted.x, wanted.y, wanted.z})) : fitted(form.shape, wanted);
}

bool ThingForm::is_valid() const {
    if (model && (shape != Shape::Box || !model->is_valid())) {
        return false;
    }
    return facts_of(shape) != nullptr && facts_of(material) != nullptr && color <= kWhite &&
           size.is_valid() && fitted(*this, size) == size;
}

float ThingForm::kilograms() const {
    const auto metres = size.metres();
    return metres.x * metres.y * metres.z * facts_of(shape)->filled * facts_of(material)->density;
}

float ThingForm::reach_metres() const {
    const auto metres = size.metres();
    return 0.5F * std::sqrt(metres.x * metres.x + metres.y * metres.y + metres.z * metres.z);
}

}  // namespace vw::things
