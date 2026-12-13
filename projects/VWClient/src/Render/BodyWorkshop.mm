#include <VWClient/Render/BodyWorkshop.hpp>

#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Body/FormFile.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>
#include <VWClientCore/Look/ShownFigure.hpp>

#include <mutex>
#include <optional>
#include <span>
#include <string>

namespace vw::client {
namespace {

std::span<const std::byte> bytes_of(NSData* data) {
    return {static_cast<const std::byte*>(data.bytes), data.length};
}

struct Pattern {
    PersonFile person;
    FormFile form;
};

/// All that somebody wears on points of their body, in the order of the slots.
std::vector<Wearables::Thing> things_in(const avatar::AvatarLook& look, const Wearables& wearables) {
    std::vector<Wearables::Thing> things;
    for (std::size_t i = 0; i < avatar::Skeleton::kSlots.size() && things.size() < JoinedBody::kMaxThings; ++i) {
        const auto slot = avatar::Skeleton::kSlots.id_at(i);
        if (const auto number = look.item(slot).id; number != avatar::LookItemId{}) {
            if (auto thing = wearables.find(slot, number)) {
                things.push_back(std::move(thing));
            }
        }
    }
    return things;
}

}  // namespace

class BodyWorkshop::Patterns {
public:
    Patterns(id<MTLDevice> device, NSURL* folder) : device_(device), folder_(folder) {}

    [[nodiscard]] std::shared_ptr<const PersonBody> make(const avatar::AvatarLook& look) {
        const auto things = things_in(look, wearables);
        const auto pattern = look.has_sliders() || !things.empty() ? pattern_of(look) : nullptr;
        if (pattern == nullptr) {
            return nullptr;
        }
        const auto formed = pattern->form.apply(pattern->person, look);
        if (!things.empty()) {
            return join(pattern->person, formed, things, avatar::BodyProportions{look});
        }
        return std::make_shared<const PersonBody>(device_, formed.shape, formed.low, formed.size, formed.move_size,
                                                  formed.points);
    }

    /// Whether somebody needs a body of their own.
    [[nodiscard]] bool changes(const avatar::AvatarLook& look) const {
        return look.has_sliders() || !things_in(look, wearables).empty();
    }

    Wearables wearables;

private:
    [[nodiscard]] std::shared_ptr<const PersonBody> join(const PersonFile& person, const FormedBody& body,
                                                         const std::vector<Wearables::Thing>& things,
                                                         const avatar::BodyProportions& proportions) const {
        std::vector<const ThingMesh*> meshes;
        WornThings worn{.person_points = body.points.size()};
        for (const auto& thing : things) {
            meshes.push_back(&thing->mesh);
            worn.surfaces.insert(worn.surfaces.end(), thing->surfaces.begin(), thing->surfaces.end());
            worn.usual.push_back(Hanging::at(thing->point, proportions));
        }
        auto joined = JoinedBody::join(person, body.points, body.low, body.size, meshes);
        worn.levels = std::move(joined.levels);
        worn.places = std::move(joined.places);
        worn.indices = upload(device_, joined.indices);
        return std::make_shared<const PersonBody>(device_, body.shape, body.low, body.size, body.move_size,
                                                  joined.points, std::make_shared<const WornThings>(std::move(worn)));
    }

    /// Null for someone whom nobody can change.
    [[nodiscard]] std::shared_ptr<const Pattern> pattern_of(const avatar::AvatarLook& look) {
        const std::scoped_lock lock{mutex_};
        const auto* set = ClothesSet::worn_in(look);
        const auto dressed = set == nullptr ? nullptr : pattern_named(set->file_name(look.person()));
        return dressed == nullptr ? pattern_named(look.person()) : dressed;
    }

    [[nodiscard]] std::shared_ptr<const Pattern> pattern_named(const std::string& name) {
        const auto [found, is_new] = patterns_.try_emplace(name);
        if (is_new) {
            found->second = read(@(name.c_str()));
        }
        return found->second;
    }

    [[nodiscard]] std::shared_ptr<const Pattern> read(NSString* name) const {
        NSURL* url = [folder_ URLByAppendingPathComponent:name];
        auto person = PersonFile::read(bytes_of(
            [NSData dataWithContentsOfURL:[url URLByAppendingPathExtension:@"vwperson"]]));
        auto form = person ? FormFile::read(bytes_of([NSData dataWithContentsOfURL:
                                 [url URLByAppendingPathExtension:@"vwform"]]), *person)
                           : std::nullopt;
        if (form) {
            person->improve_order();
        }
        return form ? std::make_shared<const Pattern>(std::move(*person), std::move(*form)) : nullptr;
    }

    id<MTLDevice> device_;
    NSURL* folder_;
    std::mutex mutex_;
    std::map<std::string, std::shared_ptr<const Pattern>> patterns_;
};

BodyWorkshop::BodyWorkshop(id<MTLDevice> device, NSURL* folder)
    : patterns_(std::make_shared<Patterns>(device, folder)),
      own_queue_(dispatch_queue_create("Own body", dispatch_queue_attr_make_with_qos_class(
                                                       DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0))),
      queue_(dispatch_queue_create("Bodies", dispatch_queue_attr_make_with_qos_class(
                                                 DISPATCH_QUEUE_SERIAL, QOS_CLASS_UTILITY, 0))) {}

std::shared_ptr<const PersonBody> BodyWorkshop::body_of(PlayerId player,
                                                        const std::shared_ptr<const avatar::AvatarLook>& look) {
    const auto known = wearers_.find(player);
    if (look == nullptr || (known == wearers_.end() && !patterns_->changes(*look))) {
        return nullptr;
    }
    auto& wearer = known == wearers_.end() ? wearers_[player] : known->second;
    wearer.seen_in = frame_;
    if (wearer.fitting->want(look)) {
        const auto fitting = wearer.fitting;
        const auto patterns = patterns_;
        dispatch_async(player == ShownFigure::kId ? own_queue_ : queue_, ^{
          fitting->work([&](const avatar::AvatarLook& wanted) { return patterns->make(wanted); });
        });
    }
    return wearer.fitting->made();
}

Wearables& BodyWorkshop::wearables() {
    return patterns_->wearables;
}

void BodyWorkshop::end_frame() {
    std::erase_if(wearers_, [&](const auto& entry) { return entry.second.seen_in != frame_; });
    ++frame_;
}

}  // namespace vw::client
