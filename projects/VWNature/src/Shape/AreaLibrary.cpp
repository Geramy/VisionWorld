#include <VWNature/Shape/AreaLibrary.hpp>

#include <atomic>

namespace vw::nature {

AreaLibrary::AreaLibrary(std::uint64_t seed, std::size_t max_areas)
    : plan_(seed),
      hill_(seed),
      fine_(seed),
      keeper_(
          [this](const LandAreaId& id, const std::atomic<bool>& should_stop) {
              return LandArea::make(plan_, hill_, fine_, id, should_stop);
          },
          max_areas) {}

}  // namespace vw::nature
