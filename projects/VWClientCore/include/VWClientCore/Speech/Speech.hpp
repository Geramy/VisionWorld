#pragma once

#include <VWClientCore/Speech/Remark.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace vw::client {

/// What hangs above a speaker's head, for as long as it takes to read.
class Speech {
public:
    explicit Speech(Remark remark);

    [[nodiscard]] const std::string& text() const { return remark_.text; }
    /// From 0 to 1. 0 once its time is over.
    [[nodiscard]] float opacity(TimePoint now) const;
    [[nodiscard]] bool is_over(TimePoint now) const {
        return now > remark_.heard_at && opacity(now) <= 0.0F;
    }

    /// How long people need to notice and read a text, with its end faded away.
    [[nodiscard]] static float seconds_for(std::string_view text);

    /// Moves to where it covers no face, see FaceRoom, or fades when there is no such place.
    /// Gently, but the first call takes the place at once.
    void make_room(std::optional<float> lift_metres, float seconds);
    [[nodiscard]] float lift_metres() const { return lift_metres_; }
    [[nodiscard]] float room_opacity() const { return room_opacity_; }

private:
    Remark remark_;
    float seconds_;
    bool has_place_ = false;
    float lift_metres_ = 0.0F;
    float room_opacity_ = 0.0F;
};

}  // namespace vw::client
