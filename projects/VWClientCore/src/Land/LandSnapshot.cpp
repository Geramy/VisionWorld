#include <VWClientCore/Land/LandSnapshot.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Globe/PiecesAround.hpp>

#include <algorithm>

namespace vw::client {

bool LandSnapshot::reaches(const wire::WorldPosition& place, float metres) const {
    return std::ranges::all_of(
        globe::PiecesAround::within(double{metres}, place_of(place), globe::PieceId::kFinest),
        [&](const auto& near) { return chunks.find(near.piece) != nullptr; });
}

}  // namespace vw::client
