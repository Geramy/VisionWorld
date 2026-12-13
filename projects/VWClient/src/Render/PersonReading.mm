#include <VWClient/Render/PersonReading.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Body/FormFile.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>

#include <algorithm>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

std::string wrong_format(std::uint32_t version) {
    return ". People files have format " + std::to_string(version) + ", this app knows up to " +
           std::to_string(PersonFile::kVersion);
}

std::span<const std::byte> bytes_of(NSData* data) {
    return {static_cast<const std::byte*>(data.bytes), data.length};
}

/// What a person can change of themselves, if somebody drew it.
std::vector<avatar::LookSlider> sliders_of(const FormFile& form) {
    std::vector<avatar::LookSlider> sliders;
    for (std::size_t i = 0; i < avatar::Skeleton::kSliders.size(); ++i) {
        if (const auto slider = avatar::Skeleton::kSliders.id_at(i); form.has(slider)) {
            sliders.push_back(slider);
        }
    }
    return sliders;
}

std::optional<FormFile> form_of(NSURL* folder, const std::string& name, const PersonFile& person) {
    NSURL* url = [[folder URLByAppendingPathComponent:@(name.c_str())] URLByAppendingPathExtension:@"vwform"];
    return FormFile::read(bytes_of([NSData dataWithContentsOfURL:url]), person);
}

/// Empty when it cannot be drawn, and the log says why.
std::optional<PersonFile> person_in(NSURL* url, OrderNote* order) {
    NSData* data = [NSData dataWithContentsOfURL:url];
    auto file = PersonFile::read(bytes_of(data));
    if (file) {
        if (order != nullptr) {
            order->improve(*file);
        }
        return file;
    }
    const auto version = PersonFile::version_of(bytes_of(data)).value_or(PersonFile::kVersion);
    StartupLog::write(std::string{"This person cannot be drawn: "} + url.lastPathComponent.UTF8String +
                      (version <= PersonFile::kVersion ? "" : wrong_format(version)));
    return std::nullopt;
}

}  // namespace

std::string PersonReading::name_of(NSURL* file) {
    return file.lastPathComponent.stringByDeletingPathExtension.UTF8String;
}

NSURL* PersonReading::file_of(NSURL* folder, const std::string& name) {
    return [[folder URLByAppendingPathComponent:@(name.c_str())] URLByAppendingPathExtension:@"vwperson"];
}

NSArray<NSURL*>* PersonReading::files_in(NSURL* folder) {
    NSArray<NSURL*>* all = [NSFileManager.defaultManager contentsOfDirectoryAtURL:folder
                                                       includingPropertiesForKeys:nil
                                                                          options:0
                                                                            error:nil];
    NSMutableArray<NSURL*>* people = [NSMutableArray array];
    NSMutableArray<NSURL*>* dressed = [NSMutableArray array];
    for (NSURL* url in all) {
        if (![url.pathExtension isEqualToString:@"vwperson"]) {
            continue;
        }
        const auto name = name_of(url);
        if (avatar::AvatarLook{}.set_person(name)) {
            [people addObject:url];
        } else if (std::ranges::any_of(kClothesSets, [&](const ClothesSet& set) {
                       return name.ends_with(std::string{"."}.append(set.name));
                   })) {
            [dressed addObject:url];
        }
    }
    return [people arrayByAddingObjectsFromArray:dressed];
}

std::optional<PersonReading> PersonReading::of(NSURL* file, OrderNote* order, id<MTLDevice> device,
                                               PictureLibrary& library) {
    auto person = person_in(file, order);
    if (!person) {
        return std::nullopt;
    }
    auto model = std::make_unique<PersonModel>(device, *person, library);
    if (!model->is_whole()) {
        StartupLog::write(std::string{"Pictures of this person are missing: "} + file.lastPathComponent.UTF8String);
        return std::nullopt;
    }
    return PersonReading{name_of(file), *std::move(person), std::move(model)};
}

std::vector<std::string> PersonReading::pictures() const {
    std::vector<std::string> names;
    for (const auto& surface : file.surfaces()) {
        for (const auto& picture : {surface.color, surface.slope}) {
            if (!picture.empty() && std::ranges::find(names, picture) == names.end()) {
                names.push_back(picture);
            }
        }
    }
    return names;
}

PersonNote PersonReading::learn(const PointColors& points, NSURL* folder) {
    model->learn_colors(file, points);
    auto note = PersonNote::of(name, model->colors());
    if (const auto form = form_of(folder, name, file)) {
        note.sliders = sliders_of(*form);
        model->learn_build({file, *form});
    }
    return note;
}

}  // namespace vw::client
