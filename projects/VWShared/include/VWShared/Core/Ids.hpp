#pragma once

#include <cstdint>

namespace vw {

/// Distinct types, so one kind of id cannot be passed where another is meant.
enum class PlayerId : std::uint64_t {};
enum class PeerId : std::uint64_t {};

/// Someone with an account. Unlike a PlayerId, which lasts one visit, it stays the
/// same for good, so it can own land.
enum class PersonId : std::uint64_t {};
enum class GroupId : std::uint64_t {};
/// A parcel, city, state or country.
enum class AreaId : std::uint64_t {};
/// Something that people put on land.
enum class ThingId : std::uint64_t {};
/// Chosen by chance, so nobody can guess one.
enum class MessageId : std::uint64_t {};

}  // namespace vw
