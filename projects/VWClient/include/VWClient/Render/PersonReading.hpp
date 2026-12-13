#pragma once

#include <VWClient/Render/OrderNote.hpp>
#include <VWClient/Render/PersonModel.hpp>
#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClient/Render/PointColors.hpp>
#include <VWClientCore/Body/PersonFile.hpp>
#include <VWClientCore/Look/PersonNote.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace vw::client {

/// Somebody who is read from the app's files, until they can be drawn. Their pictures are in a library.
struct PersonReading {
    std::string name;
    PersonFile file;
    std::unique_ptr<PersonModel> model;

    /// The people, and after them the same people in other clothes; see ClothesSet.
    [[nodiscard]] static NSArray<NSURL*>* files_in(NSURL* folder);
    [[nodiscard]] static NSURL* file_of(NSURL* folder, const std::string& name);
    [[nodiscard]] static std::string name_of(NSURL* file);

    /// Nobody when something is missing or wrong, and the log says what. Without `order` the triangles
    /// stay as they are, for whoever is not drawn.
    [[nodiscard]] static std::optional<PersonReading> of(NSURL* file, OrderNote* order, id<MTLDevice> device,
                                                         PictureLibrary& library);

    /// What it took from the library, each name once.
    [[nodiscard]] std::vector<std::string> pictures() const;
    /// After the pictures were published.
    [[nodiscard]] PersonNote learn(const PointColors& points, NSURL* folder);
};

}  // namespace vw::client
