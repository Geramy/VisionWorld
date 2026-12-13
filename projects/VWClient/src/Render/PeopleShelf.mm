#include <VWClient/Render/PeopleShelf.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Body/FormFile.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>

#include <malloc/malloc.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <optional>
#include <string>

namespace vw::client {
namespace {

std::string name_of(NSURL* file) {
    return file.lastPathComponent.stringByDeletingPathExtension.UTF8String;
}

/// The people, and after them the same people in other clothes; see ClothesSet.
NSArray<NSURL*>* person_files(NSURL* folder) {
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

std::string wrong_format(std::uint32_t version) {
    return ". People files have format " + std::to_string(version) + ", this app knows up to " +
           std::to_string(PersonFile::kVersion);
}

std::span<const std::byte> bytes_of(NSData* data) {
    return {static_cast<const std::byte*>(data.bytes), data.length};
}

/// What the order of the triangles saves, for the log.
class OrderNote {
public:
    void improve(PersonFile& file) {
        const auto start = std::chrono::steady_clock::now();
        before_ += file.points_per_triangle();
        file.improve_order();
        after_ += file.points_per_triangle();
        seconds_ += std::chrono::steady_clock::now() - start;
        ++files_;
    }

    [[nodiscard]] std::string in_words() const {
        std::array<char, 128> text{};
        std::snprintf(text.data(), text.size(),
                      "Points worked out for each triangle of people: %.2f, and %.2f in the order of the files. "
                      "Sorting took %.0f ms",
                      static_cast<double>(after_ / files_), static_cast<double>(before_ / files_),
                      seconds_.count() * 1000.0);
        return text.data();
    }

private:
    float before_ = 0.0F;
    float after_ = 0.0F;
    float files_ = 0.0F;
    std::chrono::duration<double> seconds_{0};
};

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

}  // namespace

PeopleShelf::PeopleShelf(id<MTLDevice> device, id<MTLLibrary> library, const PictureLibrary::Source& source)
    : shared_(std::make_shared<Shared>(device, source)) {
    const auto shared = shared_;
    NSURL* folder = source.folder;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
      // Files and pictures that were copied go at once, and not whenever this thread ends.
      @autoreleasepool {
          load(*shared, device, library, folder);
      }
      // The program would keep what is free again for later, and the system counts that as used.
      malloc_zone_pressure_relief(nullptr, 0);
    });
}

void PeopleShelf::load(Shared& shared, id<MTLDevice> device, id<MTLLibrary> library, NSURL* folder) {
    std::vector<PersonFile> files;
    std::vector<std::string> names;
    OrderNote order;
    for (NSURL* url in person_files(folder)) @autoreleasepool {
        NSData* data = [NSData dataWithContentsOfURL:url];
        auto file = PersonFile::read(bytes_of(data));
        if (file) {
            order.improve(*file);
            PersonModel model{device, *file, shared.library};
            if (model.is_whole()) {
                shared.models.push_back(std::move(model));
                names.push_back(name_of(url));
                if (!ClothesSet::is_file_name(names.back())) {
                    shared.cast.add(names.back());
                }
                files.push_back(std::move(*file));
                continue;
            }
        }
        const auto version = PersonFile::version_of(bytes_of(data)).value_or(PersonFile::kVersion);
        StartupLog::write(std::string{"This person cannot be drawn: "} + url.lastPathComponent.UTF8String +
                          (version <= PersonFile::kVersion ? "" : wrong_format(version)));
    }
    shared.library.publish();
    const PointColors points{device, library, shared.library};
    auto notes = std::make_shared<std::vector<PersonNote>>();
    for (std::size_t i = 0; i < files.size(); ++i) {
        shared.models[i].learn_colors(files[i], points);
        notes->push_back(PersonNote::of(names[i], shared.models[i].colors()));
        if (const auto form = form_of(folder, names[i], files[i])) {
            notes->back().sliders = sliders_of(*form);
            shared.models[i].learn_build({files[i], *form});
        }
    }
    shared.notes = std::move(notes);
    StartupLog::write(shared.models.empty()
                          ? "No people in this app, so the others are simple figures. See VW_PEOPLE_DIR"
                          : "People to draw: " + std::to_string(shared.models.size()) + ". " + order.in_words());
    shared.is_ready = true;
}

const std::vector<PersonModel>& PeopleShelf::models() const {
    static const std::vector<PersonModel> kNobody;
    return shared_->is_ready ? shared_->models : kNobody;
}

const PersonModel& PeopleShelf::model_of(PlayerId player, const avatar::AvatarLook* look) const {
    if (look != nullptr) {
        if (const auto* chosen = PersonNote::worn_in(*look, *shared_->notes)) {
            return shared_->models[static_cast<std::size_t>(chosen - shared_->notes->data())];
        }
    }
    return shared_->models[shared_->cast.pick(player)];
}

}  // namespace vw::client
