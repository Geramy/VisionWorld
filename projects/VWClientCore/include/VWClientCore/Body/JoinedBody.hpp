#pragma once

#include <VWClientCore/Body/BoneFrames.hpp>
#include <VWClientCore/Body/PersonFile.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::client {

/// Something that can hang on people, such as glasses or a hat. Its own point, which lies on that
/// of the body, is at 0, with y up and z forward.
struct ThingMesh {
    static constexpr std::size_t kMaxSurfaces = 2;

    /// The finest first. People with more levels use the last one for all others.
    struct Level {
        /// Bones and weights do not count.
        std::vector<PersonFile::Point> points;
        std::vector<std::uint16_t> solid;
        /// With holes.
        std::vector<std::uint16_t> cut;
        /// What blends with what is behind, such as the lenses of glasses.
        std::vector<std::uint16_t> soft;
    };

    /// Places of points go from `low` to `low + size`, in metres.
    avatar::Vector3 low;
    avatar::Vector3 size;
    std::vector<Level> levels;
    /// At most kMaxSurfaces.
    std::uint32_t surface_count = 1;
};

/// A body and the things on it as one mesh, so that one draw shows all of them. Each thing
/// follows a bone of its own, which is set in every frame: see Hanging. So it can move, change
/// hands or disappear, and the mesh stays.
struct JoinedBody {
    static constexpr std::size_t kMaxThings = 8;

    /// How a thing lies between the points of the body.
    struct Place {
        /// Of the thing's own point.
        avatar::Vector3 middle;
        /// How many metres of the thing are one metre here.
        float metres = 1.0F;

        /// `thing` takes points of the thing into the world; see Hanging::frame().
        [[nodiscard]] BoneFrames::Frame bone(const BoneFrames::Frame& thing) const;
    };

    std::vector<PersonFile::Point> points;
    /// Their moves are those of the person.
    std::vector<PersonFile::Level> levels;
    std::vector<std::uint16_t> indices;
    /// In the order of the things. Thing i follows bone BoneFrames::kCount + i.
    std::vector<Place> places;

    /// `points` are those of the person, perhaps after some sliders, between `low` and
    /// `low + size`. Surfaces of things count on after those of the person. Things beyond
    /// kMaxThings are left out, and so is a level of one that has no room.
    [[nodiscard]] static JoinedBody join(const PersonFile& person, std::span<const PersonFile::Point> points,
                                         const avatar::Vector3& low, const avatar::Vector3& size,
                                         std::span<const ThingMesh* const> things);
};

}  // namespace vw::client
