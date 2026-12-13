#include <VWClient/Render/PeopleShelf.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Render/OrderNote.hpp>
#include <VWClientCore/Body/FormFile.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>

#include <malloc/malloc.h>

#include <algorithm>
#include <cstddef>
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
        dressed.state = State::There;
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
    auto& dressed = shared.models[number];
    auto person = read(url, order, shared.device, shared.library);
    if (!person) {
        dressed.state = State::Broken;
        return;
    }
    shared.library.publish();
    static_cast<void>(person->learn({shared.device, shared.shaders, shared.library}, folder));
    dressed.model = std::move(person->model);
    dressed.state = State::There;
}

PeopleShelf::Dressed* PeopleShelf::chosen_by(const avatar::AvatarLook& look) const {
    const auto& notes = *shared_->notes;
    const auto* chosen = PersonNote::worn_in(look, notes);
    return chosen == nullptr ? nullptr : &shared_->models[static_cast<std::size_t>(chosen - notes.data())];
}

bool PeopleShelf::is_waiting_for(const avatar::AvatarLook& look) const {
    const auto* dressed = chosen_by(look);
    const auto state = dressed == nullptr ? State::There : dressed->state.load();
    return state == State::Left || state == State::Wanted;
}

bool PeopleShelf::has_read_clothes() const {
    if (!shared_->is_ready) {
        return false;
    }
    // Those in other clothes come after all in their own.
    const auto own = static_cast<std::ptrdiff_t>(shared_->cast.size());
    return std::any_of(shared_->models.begin() + own, shared_->models.end(),
                       [](const Dressed& one) { return one.state == State::There; });
}

const PersonModel& PeopleShelf::model_of(PlayerId player, const avatar::AvatarLook* look) const {
    auto* dressed = look == nullptr ? nullptr : chosen_by(*look);
    if (dressed != nullptr && dressed->state == State::There) {
        return *dressed->model;
    }
    if (auto left = State::Left; dressed != nullptr && dressed->state.compare_exchange_strong(left, State::Wanted)) {
        const auto shared = shared_;
        const auto number = static_cast<std::size_t>(PersonNote::worn_in(*look, *shared->notes) - shared->notes->data());
        dispatch_async(shared->queue, ^{
          @autoreleasepool {
              load(*shared, number);
          }
          malloc_zone_pressure_relief(nullptr, 0);
        });
    }
    if (dressed != nullptr) {
        if (const auto* own = PersonNote::named(look->person(), *shared_->notes)) {
            return *shared_->models[static_cast<std::size_t>(own - shared_->notes->data())].model;
        }
    }
    return *shared_->models[shared_->cast.pick(player)].model;
}

}  // namespace vw::client
