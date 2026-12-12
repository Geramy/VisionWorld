#include <VWClientCore/Look/SliderGroup.hpp>

#include <algorithm>
#include <iterator>
#include <utility>

namespace vw::client {
namespace {

using enum avatar::LookSlider;

const std::vector<SliderGroup>& everything() {
    static const std::vector<SliderGroup> kAll{
        {"Body", {Height, Masculine, Weight, Muscle, Age}},
        {"Chest, belly and hips",
         {TorsoLength, ShoulderWidth, ChestSize, BreastSize, BreastHeight, Belly, WaistWidth, HipWidth, ButtSize}},
        {"Arms and legs", {ArmLength, ArmWidth, HandSize, LegLength, ThighWidth, CalfWidth, FootSize}},
        {"Head and neck", {HeadSize, NeckLength, NeckWidth}},
        {"Face", {FaceWidth, FaceLength, FaceFullness, ForeheadHeight, Cheekbones, JawWidth}},
        {"Eyes and eyebrows", {EyeSize, EyeSpacing, EyeHeight, EyeTilt, EyelidFold, BrowHeight, BrowAngle}},
        {"Nose", {NoseWidth, NoseLength, NoseDepth, NoseBridge, NoseTip, NostrilWidth}},
        {"Mouth and chin", {MouthWidth, MouthHeight, UpperLip, LowerLip, ChinLength, ChinWidth, ChinDepth}},
        {"Ears", {EarSize, EarAngle}},
    };
    return kAll;
}

}  // namespace

std::vector<SliderGroup> SliderGroup::of(std::span<const avatar::LookSlider> available) {
    std::vector<SliderGroup> groups;
    for (const auto& group : everything()) {
        SliderGroup found{group.title, {}};
        std::ranges::copy_if(group.sliders, std::back_inserter(found.sliders), [&](avatar::LookSlider slider) {
            return std::ranges::find(available, slider) != available.end();
        });
        if (!found.sliders.empty()) {
            groups.push_back(std::move(found));
        }
    }
    return groups;
}

}  // namespace vw::client
