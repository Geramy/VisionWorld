#include <VWClient/Render/BodyWorkshop.hpp>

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

}  // namespace

class BodyWorkshop::Patterns {
public:
    Patterns(id<MTLDevice> device, NSURL* folder) : device_(device), folder_(folder) {}

    [[nodiscard]] std::shared_ptr<const PersonBody> make(const avatar::AvatarLook& look) {
        const auto pattern = look.has_sliders() ? pattern_of(look) : nullptr;
        if (pattern == nullptr) {
            return nullptr;
        }
        const auto body = pattern->form.apply(pattern->person, look);
        return std::make_shared<const PersonBody>(device_, body.shape, body.low, body.size, body.move_size,
                                                  body.points);
    }

private:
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
    if (look == nullptr || (known == wearers_.end() && !look->has_sliders())) {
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

void BodyWorkshop::end_frame() {
    std::erase_if(wearers_, [&](const auto& entry) { return entry.second.seen_in != frame_; });
    ++frame_;
}

}  // namespace vw::client
