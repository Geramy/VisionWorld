#include <VWClient/Debug/PassTimes.hpp>

#import <QuartzCore/QuartzCore.h>

#include <utility>

namespace vw::client {
namespace {

id<MTLCounterSet> time_stamps(id<MTLDevice> device) {
    if ([device supportsCounterSampling:MTLCounterSamplingPointAtStageBoundary]) {
        for (id<MTLCounterSet> set in device.counterSets) {
            if ([set.name isEqualToString:MTLCommonCounterSetTimestamp]) {
                return set;
            }
        }
    }
    return nil;
}

}  // namespace

void PassStamps::attach(MTLRenderPassDescriptor* pass) const {
    if (buffer == nil) {
        return;
    }
    MTLRenderPassSampleBufferAttachmentDescriptor* stamps = pass.sampleBufferAttachments[0];
    stamps.sampleBuffer = buffer;
    stamps.startOfVertexSampleIndex = first;
    stamps.endOfVertexSampleIndex = first + 1;
    stamps.startOfFragmentSampleIndex = first + 2;
    stamps.endOfFragmentSampleIndex = first + 3;
}

PassTimes::Clock PassTimes::Clock::now(id<MTLDevice> device) {
    MTLTimestamp processor = 0;
    Clock clock;
    [device sampleTimestamps:&processor gpuTimestamp:&clock.ticks];
    clock.seconds = CACurrentMediaTime();
    return clock;
}

PassTimes::PassTimes(id<MTLDevice> device) : device_(device) {
    id<MTLCounterSet> set = time_stamps(device);
    if (set == nil) {
        return;
    }
    MTLCounterSampleBufferDescriptor* wanted = [MTLCounterSampleBufferDescriptor new];
    wanted.counterSet = set;
    wanted.sampleCount = kPasses * PassStamps::kCount;
    wanted.storageMode = MTLStorageModeShared;
    for (auto& slot : *slots_) {
        slot.buffer = [device newCounterSampleBufferWithDescriptor:wanted error:nil];
    }
    began_ = Clock::now(device);
}

void PassTimes::begin_frame() {
    is_stamped_ = {};
    auto& slot = (*slots_)[next_];
    if (slot.buffer == nil || slot.is_read) {
        slot_ = nullptr;
        return;
    }
    slot_ = &slot;
    next_ = (next_ + 1) % slots_->size();
}

PassStamps PassTimes::stamps(Pass pass) {
    if (slot_ == nullptr) {
        return {};
    }
    const auto number = static_cast<NSUInteger>(pass);
    is_stamped_[number] = true;
    return {slot_->buffer, number * PassStamps::kCount};
}

void PassTimes::watch(id<MTLCommandBuffer> commands, std::function<void(const ChipTimes&)> tell) {
    auto* slot = std::exchange(slot_, nullptr);
    if (slot == nullptr) {
        return;
    }
    slot->is_read = true;
    const auto keeps_slot = slots_;
    const auto began = began_;
    const auto is_stamped = is_stamped_;
    id<MTLDevice> device = device_;
    [commands addCompletedHandler:^(id<MTLCommandBuffer>) {
      constexpr double kLongEnough = 1.0;
      const auto now = Clock::now(device);
      const auto passed = now.seconds - began.seconds;
      NSData* data = [slot->buffer resolveCounterRange:NSMakeRange(0, kPasses * PassStamps::kCount)];
      if (data != nil && passed > kLongEnough && now.ticks > began.ticks) {
          const auto* stamps = static_cast<const MTLCounterResultTimestamp*>(data.bytes);
          const auto tick = passed / static_cast<double>(now.ticks - began.ticks);
          ChipTimes times{};
          bool is_whole = true;
          for (std::size_t i = 0; i < times.size(); ++i) {
              if (is_stamped[i / 2]) {
                  const auto from = stamps[2 * i].timestamp;
                  const auto to = stamps[2 * i + 1].timestamp;
                  is_whole = is_whole && from != MTLCounterErrorValue && to != MTLCounterErrorValue && to >= from;
                  times[i] = is_whole ? static_cast<double>(to - from) * tick : 0.0;
              }
          }
          if (is_whole) {
              tell(times);
          }
      }
      (void)keeps_slot;
      slot->is_read = false;
    }];
}

}  // namespace vw::client
