#include <VWClientCore/Options/VoiceOptions.hpp>

#include <string>
#include <utility>

namespace vw::client {

void VoiceOptions::add(OptionList& options, const std::shared_ptr<NeighbourLink>& neighbours) {
    const auto add = [&](std::string id, std::string name, std::string symbol, auto applies,
                         auto act) {
        options.add(Ability::Person,
                    {.id = std::move(id),
                     .name = std::move(name),
                     .symbol = std::move(symbol),
                     .applies =
                         [neighbours, applies](const Target& target) {
                             // Elsewhere nobody is heard anyway.
                             return neighbours->keeps_private &&
                                    applies(neighbours->mutes, target.player);
                         },
                     .act = [neighbours, act](
                                const Target& target) { act(neighbours->mutes, target.player); }});
    };
    add("mute", "Mute voice", "speaker.slash.fill",
        [](const MuteList& mutes, PlayerId player) { return !mutes.is_muted(player); },
        [](MuteList& mutes, PlayerId player) { mutes.mute(player, true); });
    add("unmute", "Hear again", "speaker.wave.2.fill",
        [](const MuteList& mutes, PlayerId player) {
            return mutes.is_muted(player) && !mutes.is_everybody_muted();
        },
        [](MuteList& mutes, PlayerId player) { mutes.mute(player, false); });
    add("mute-everybody", "Mute everybody near me", "person.3.fill",
        [](const MuteList& mutes, PlayerId) { return !mutes.is_everybody_muted(); },
        [](MuteList& mutes, PlayerId) { mutes.mute_everybody(true); });
    add("unmute-everybody", "Hear people again", "speaker.wave.3.fill",
        [](const MuteList& mutes, PlayerId) { return mutes.is_everybody_muted(); },
        [](MuteList& mutes, PlayerId) { mutes.mute_everybody(false); });
}

}  // namespace vw::client
