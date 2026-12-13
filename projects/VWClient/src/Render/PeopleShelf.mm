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

/// Empty when it cannot be drawn, and the log says why.
std::optional<PersonFile> person_in(NSURL* url, OrderNote& order) {
    NSData* data = [NSData dataWithContentsOfURL:url];
    auto file = PersonFile::read(bytes_of(data));
    if (file) {
        order.improve(*file);
        return file;
    }
    const auto version = PersonFile::version_of(bytes_of(data)).value_or(PersonFile::kVersion);
    StartupLog::write(std::string{"This person cannot be drawn: "} + url.lastPathComponent.UTF8String +
                      (version <= PersonFile::kVersion ? "" : wrong_format(version)));
    return std::nullopt;
}

/// Someone whose pictures are in a library, and what can be said of them.
struct Reading {
    std::string name;
    PersonFile file;
    std::unique_ptr<PersonModel> model;

    /// After the pictures were published.
    PersonNote learn(const PointColors& points, NSURL* folder) {
        model->learn_colors(file, points);
        auto note = PersonNote::of(name, model->colors());
        if (const auto form = form_of(folder, name, file)) {
            note.sliders = sliders_of(*form);
            model->learn_build({file, *form});
        }
        return note;
    }
};

std::optional<Reading> read(NSURL* url, OrderNote& order, id<MTLDevice> device, PictureLibrary& library) {
    auto file = person_in(url, order);
    if (!file) {
        return std::nullopt;
    }
    auto model = std::make_unique<PersonModel>(device, *file, library);
    if (!model->is_whole()) {
        StartupLog::write(std::string{"Pictures of this person are missing: "} + url.lastPathComponent.UTF8String);
        return std::nullopt;
    }
    return Reading{name_of(url), *std::move(file), std::move(model)};
}

}  // namespace

PeopleShelf::Shared::Shared(id<MTLDevice> its_device, id<MTLLibrary> its_shaders,
                            const PictureLibrary::Source& its_source)
    : device(its_device),
      shaders(its_shaders),
      source(its_source),
      queue(dispatch_queue_create("People", dispatch_queue_attr_make_with_qos_class(
                                                DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0))),
      library(its_device, its_source) {}

PeopleShelf::PeopleShelf(id<MTLDevice> device, id<MTLLibrary> library, const PictureLibrary::Source& source)
    : shared_(std::make_shared<Shared>(device, library, source)) {
    const auto shared = shared_;
    dispatch_async(shared->queue, ^{
      // Files and pictures that were copied go at once, and not whenever this thread ends.
      @autoreleasepool {
          load(*shared);
      }
      // The program would keep what is free again for later, and the system counts that as used.
      malloc_zone_pressure_relief(nullptr, 0);
    });
}

void PeopleShelf::load(Shared& shared) {
    OrderNote order;
    NSURL* folder = shared.source.folder;
    const auto is_left_out = [&](NSURL* url) {
        return !shared.source.brings_all_clothes && ClothesSet::is_file_name(name_of(url));
    };
    std::vector<Reading> people;
    for (NSURL* url in person_files(folder)) @autoreleasepool {
        if (is_left_out(url)) {
            continue;
        }
        if (auto person = read(url, order, shared.device, shared.library)) {
            if (!ClothesSet::is_file_name(person->name)) {
                shared.cast.add(person->name);
            }
            people.push_back(*std::move(person));
        }
    }
    shared.library.publish();
    auto notes = std::make_shared<std::vector<PersonNote>>();
    const PointColors points{shared.device, shared.shaders, shared.library};
    for (auto& person : people) @autoreleasepool {
        notes->push_back(person.learn(points, folder));
        auto& dressed = shared.models.emplace_back();
        dressed.model = std::move(person.model);
        dressed.is_there = true;
        dressed.is_wanted = true;
    }
    people.clear();
    // Whoever chooses clothes has to know their colors, which come from the pictures.
    for (NSURL* url in person_files(folder)) @autoreleasepool {
        if (!is_left_out(url)) {
            continue;
        }
        PictureLibrary only_now{shared.device, shared.source};
        if (auto person = read(url, order, shared.device, only_now)) {
            only_now.publish();
            notes->push_back(person->learn({shared.device, shared.shaders, only_now}, folder));
            shared.models.emplace_back();
        }
    }
    shared.notes = std::move(notes);
    StartupLog::write(shared.models.empty()
                          ? "No people in this app, so the others are simple figures. See VW_PEOPLE_DIR"
                          : "People to draw: " + std::to_string(shared.models.size()) + ". " + order.in_words());
    shared.is_ready = true;
}

void PeopleShelf::load(Shared& shared, std::size_t number) {
    OrderNote order;
    NSURL* folder = shared.source.folder;
    NSURL* url = [[folder URLByAppendingPathComponent:@((*shared.notes)[number].name.c_str())]
        URLByAppendingPathExtension:@"vwperson"];
    if (auto person = read(url, order, shared.device, shared.library)) {
        shared.library.publish();
        static_cast<void>(person->learn({shared.device, shared.shaders, shared.library}, folder));
        auto& dressed = shared.models[number];
        dressed.model = std::move(person->model);
        dressed.is_there = true;
    }
}

const PersonModel& PeopleShelf::model_of(PlayerId player, const avatar::AvatarLook* look) const {
    const auto& notes = *shared_->notes;
    const auto number_of = [&](const PersonNote* note) { return static_cast<std::size_t>(note - notes.data()); };
    if (look != nullptr) {
        if (const auto* chosen = PersonNote::worn_in(*look, notes)) {
            const auto number = number_of(chosen);
            auto& dressed = shared_->models[number];
            if (dressed.is_there) {
                return *dressed.model;
            }
            if (!dressed.is_wanted.exchange(true)) {
                const auto shared = shared_;
                dispatch_async(shared->queue, ^{
                  @autoreleasepool {
                      load(*shared, number);
                  }
                });
            }
            if (const auto* plain = PersonNote::named(look->person(), notes)) {
                return *shared_->models[number_of(plain)].model;
            }
        }
    }
    return *shared_->models[shared_->cast.pick(player)].model;
}

}  // namespace vw::client
