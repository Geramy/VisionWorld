#include <VWClient/Graphics/LayerQuality.hpp>

#include <atomic>
#include <numeric>

namespace vw::client {
namespace {

std::atomic<float> usual_quality{0.5F};

}  // namespace

void LayerQuality::learn_usual(float usual) {
    usual_quality = usual;
}

float LayerQuality::of(GraphicsStep step) {
    const float usual = usual_quality;
    switch (step) {
        case GraphicsStep::Low: return usual / 2.0F;
        case GraphicsStep::Usual: return usual;
        case GraphicsStep::High: return std::midpoint(usual, 1.0F);
        case GraphicsStep::Highest: return 1.0F;
    }
    return usual;
}

}  // namespace vw::client
