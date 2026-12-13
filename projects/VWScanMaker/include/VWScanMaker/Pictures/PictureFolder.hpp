#pragma once

#include <VWScanCore/Size/PicturePair.hpp>
#include <VWScanCore/Size/PlaceInRoom.hpp>

#import <Foundation/Foundation.h>
#include <simd/simd.h>

#include <map>
#include <string>
#include <vector>

namespace vw::scan {

/// The photos of one thing. Spatial photos are cut into their two pictures; all others are
/// used as they are, with the depth that a phone may have put into them.
class PictureFolder {
public:
    struct Place {
        simd_float3 position;
        simd_quatf turn;
    };

    /// Reads `photos` and fills `pictures`, an empty folder.
    PictureFolder(NSURL* photos, NSURL* pictures);

    [[nodiscard]] std::size_t picture_count() const { return pictures_; }
    [[nodiscard]] std::size_t stereo_count() const { return pairs_.size(); }
    /// Photos that could not be read.
    [[nodiscard]] const std::vector<std::string>& unreadable() const { return unreadable_; }

    /// Tells where the camera of a picture was found to be, in the axes of the model.
    void set_place(const std::string& picture, const Place& place) { places_[picture] = place; }

    /// The stereo photos of which both places are known.
    [[nodiscard]] std::vector<PicturePair> pairs() const;

    /// The pictures of which the phone has written down the place.
    [[nodiscard]] std::vector<KnownCamera> known_cameras() const;

private:
    struct Pair {
        std::string left;
        std::string right;
        float lens_distance = 0.0F;
    };

    bool add_photo(NSURL* photo, NSURL* pictures);

    std::map<std::string, Place> places_;
    std::map<std::string, avatar::Vector3> places_in_room_;
    std::vector<Pair> pairs_;
    std::vector<std::string> unreadable_;
    std::size_t pictures_ = 0;
};

}  // namespace vw::scan
