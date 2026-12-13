#include <VWClientCore/Import/PreviewDesk.hpp>

#include <VWClientCore/Import/PreviewAdvice.hpp>

#include <numbers>
#include <utility>

namespace vw::client {
namespace {

using avatar::Vector3;

Vector3 vector_of(const wire::Vec3& v) {
    return {v.x(), v.y(), v.z()};
}

constexpr float kQuarterTurn = std::numbers::pi_v<float> / 2;

bool is_same(const PreviewLink::Report& one, const PreviewLink::Report& other) {
    if (one.number != other.number || one.scale != other.scale || one.is_tipped != other.is_tipped ||
        one.spot.has_value() != other.spot.has_value()) {
        return false;
    }
    return !one.spot || (one.spot->yaw == other.spot->yaw &&
                         length(offset_between(one.spot->place, other.spot->place)) == 0.0F);
}

}  // namespace

void PreviewDesk::hear() {
    if (const auto* news = link_.models.take()) {
        model_ = *news;
        pose_.reset();
        held_.reset();
        mark_.reset();
        if (model_) {
            pose_ = PreviewPose{.scale = model_->scale};
            come_here();
        } else {
            tell();
        }
    }
    while (const auto step = link_.steps.take()) {
        if (model_) {
            take(*step);
        }
    }
}

void PreviewDesk::take(const PreviewLink::Step& step) {
    has_changed_ = true;
    if (const auto* turn = std::get_if<PreviewLink::TurnBy>(&step)) {
        pose_->yaw = std::remainder(pose_->yaw + turn->radians, 4 * kQuarterTurn);
    } else if (const auto* scale = std::get_if<PreviewLink::ScaleTo>(&step)) {
        pose_->scale = scale->scale;
        // What was too large or too small to be seen is far away or under their feet now.
        come_here();
    } else if (std::holds_alternative<PreviewLink::StandUp>(step)) {
        pose_->is_tipped = !pose_->is_tipped;
    } else if (std::holds_alternative<PreviewLink::ComeHere>(step)) {
        come_here();
    } else if (const auto* drag = std::get_if<PreviewLink::DragFor>(&step)) {
        way_ = drag->way;
    }
}

void PreviewDesk::come_here() {
    constexpr float kNearestMetres = 1.0F;
    const auto size = pose_->size(model_->facts);
    const auto here = scene_.room.to_world({.x = scene_.head.x, .z = scene_.head.z, .yaw = scene_.head.yaw});
    // So far that the whole of it is in view, but not further than can be walked to.
    const auto largest = std::max({size.x, size.y, size.z});
    const auto away = std::min(kNearestMetres + std::hypot(size.x, size.z) / 2 + largest / 2,
                               PreviewAdvice::kLongestMetres * 2);
    pose_->place = scene_.scene.at({here.x - std::sin(here.yaw) * away, 0.0F,
                                    here.z - std::cos(here.yaw) * away});
    pose_->yaw = here.yaw;
    has_changed_ = true;
}

PreviewGrip::Reach PreviewDesk::reach_of(const Pinch& pinch,
                                         const wire::WorldPosition& from) const {
    const auto place = vector_of(scene_.scene.from(from));
    const auto in_world = [&](float x, float y, float z) {
        const auto there = scene_.room.to_world({.x = x, .z = z});
        return Vector3{there.x, y + scene_.room.height(), there.z} - place;
    };
    return {.eyes = in_world(scene_.head.x, scene_.head.y, scene_.head.z),
            .hand = in_world(pinch.x, pinch.y, pinch.z),
            .is_on_glass = scene_.is_on_glass};
}

bool PreviewDesk::is_at(const Ray& look) const {
    if (!mark_) {
        return false;
    }
    const auto place = vector_of(scene_.scene.from(pose_->place));
    const Sightline line{look, scene_.room};
    const auto from = vector_of(line.at(0.0F));
    const auto along = vector_of(line.at(1.0F)) - from;
    return pose_->meets(model_->facts, from - place, along, kAimMetres) >= 0.0F;
}

void PreviewDesk::hold(PinchClaims& claims) {
    if (!held_) {
        begin(claims);
        return;
    }
    const auto pinches = claims.claimed().clicking();
    for (const auto& pinch : {pinches.other, pinches.walking}) {
        if (pinch && pinch->number == held_->pinch) {
            const auto height = height_of(pose_->place);
            pose_ = held_->grip.moved(reach_of(*pinch, held_->grip.from()), model_->facts, scene_.scene);
            pose_->place = at_height(pose_->place, height);
            has_changed_ = true;
            return;
        }
    }
    held_.reset();
}

void PreviewDesk::begin(PinchClaims& claims) {
    const auto pinches = claims.unclaimed().clicking();
    const auto& pinch = pinches.other ? pinches.other : pinches.walking;
    if (!pinch || pinch->number == last_pinch_) {
        return;
    }
    last_pinch_ = pinch->number;
    if (pinch->ray && is_at(*pinch->ray)) {
        claims.claim(pinch->number);
        held_.emplace(Held{pinch->number, {way_, *pose_, reach_of(*pinch, pose_->place)}});
    }
}

void PreviewDesk::tell() {
    const auto report = model_ ? PreviewLink::Report{model_->number, pose_->scale, pose_->is_tipped,
                                                     BuildWish::Spot{pose_->place, pose_->yaw}}
                               : PreviewLink::Report{};
    if (!is_same(report, told_)) {
        told_ = report;
        link_.reports.publish(report);
    }
}

}  // namespace vw::client
