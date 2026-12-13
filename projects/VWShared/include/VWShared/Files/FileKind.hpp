#pragma once

#include <cstdint>

namespace vw::files {

/// Part of the protocol: never reuse or renumber one.
enum class FileKind : std::uint8_t {
    /// What a model looks like; see schemas/models/ModelFile.fbs.
    Model = 0,
    /// Pictures that one or more models share.
    Page = 1,
    /// What a painted skin is made of; see schemas/looks/SkinFile.fbs.
    Skin = 2,
};

inline constexpr FileKind kLastFileKind = FileKind::Skin;

/// What becomes of a file that someone offered. Part of the protocol.
enum class FileState : std::uint8_t {
    /// Go on from the place that comes with it.
    Wanted = 0,
    Kept = 1,
    /// It is not what its name or its kind says.
    Wrong = 2,
    TooLarge = 3,
    /// This person has sent as much as they may, for now.
    TooMuch = 4,
    /// The world has no room left.
    Full = 5,
    /// The world could not keep it now. It can be tried again.
    Busy = 6,
    /// Nobody has it. The answer to a question.
    Unknown = 7,
    /// Those who run the world removed it.
    TakenAway = 8,
};

inline constexpr FileState kLastFileState = FileState::TakenAway;

}  // namespace vw::files
