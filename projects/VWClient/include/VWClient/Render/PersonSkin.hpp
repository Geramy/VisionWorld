#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClient/Render/PictureLibrary.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {

/// Somebody's painted skin on one of the people: pictures that take the place of those that the
/// person came with, in the same cut. Never changes, so it can be made on any thread.
class PersonSkin {
public:
    struct Pictures {
        std::shared_ptr<PictureLibrary> library;
        /// Those that only this skin has.
        std::vector<std::string> names;
        /// VWPersonSurface of the whole person, as in PersonModel.
        id<MTLBuffer> surfaces;
        /// So many times as bright as the usual skin, on average.
        simd_float3 brighter;
        /// The levels from this one on have no pictures.
        std::size_t bare_level;
    };

    /// `model` is PersonModel::number().
    PersonSkin(std::uint64_t model, Pictures pictures) : model_(model), pictures_(std::move(pictures)) {}
    ~PersonSkin() {
        for (const auto& name : pictures_.names) {
            pictures_.library->remove(name);
        }
    }
    PersonSkin(const PersonSkin&) = delete;
    PersonSkin& operator=(const PersonSkin&) = delete;

    [[nodiscard]] bool is_of(std::uint64_t model) const { return model_ == model; }
    [[nodiscard]] id<MTLBuffer> surfaces() const { return pictures_.surfaces; }

    /// As in VWPerson. Its colors are in the pictures already.
    [[nodiscard]] simd_float4 dye_at(std::size_t level) const {
        return simd_make_float4(level < pictures_.bare_level ? simd_float3{1, 1, 1} : pictures_.brighter, 0);
    }

private:
    std::uint64_t model_;
    Pictures pictures_;
};

}  // namespace vw::client
