#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace vw::physics {

/// The few calls and structures of AMD's HSA library that AmdDriver needs, as that library
/// and the HSA standard define them. The library is looked for when a program starts, so
/// that the same program runs on machines without it.
struct Hsa {
    struct Handle {
        std::uint64_t handle = 0;
    };
    struct Queue {
        std::uint32_t type;
        std::uint32_t features;
        void* packets;
        Handle doorbell;
        std::uint32_t size;
    };
    struct Packet {
        std::uint32_t head;
        std::uint16_t width[3];
        std::uint16_t unused;
        std::uint32_t lanes[3];
        std::uint32_t private_bytes;
        std::uint32_t group_bytes;
        std::uint64_t kernel;
        const void* arguments;
        std::uint64_t unused_too;
        Handle done;
    };
    static_assert(sizeof(Packet) == 64);
    /// What the handle of a signal points to. `start` and `end` are ticks of the chip's own
    /// clock. The library's call for them turns them into the machine's time, and corrects
    /// that now and then: two stamps read one after the other may then not fit together.
    struct Signal {
        std::int64_t kind;
        std::int64_t value;
        std::uint64_t mailbox;
        std::uint32_t event;
        std::uint32_t unused;
        std::uint64_t start;
        std::uint64_t end;
    };
    static_assert(offsetof(Signal, start) == 32);
    struct HdpFlush {
        std::uint32_t* memory;
        std::uint32_t* registers;
    };

    /// All calls return 0 when all is well.
    using Status = int;
    using Each = Status (*)(Handle, void*);

    Status (*init)();
    Status (*each_agent)(Each, void*);
    Status (*agent_info)(Handle, int, void*);
    Status (*each_pool)(Handle, Each, void*);
    Status (*pool_info)(Handle, int, void*);
    Status (*take)(Handle, std::size_t, std::uint32_t, void**);
    Status (*give_back)(void*);
    Status (*allow)(std::uint32_t, const Handle*, const std::uint32_t*, const void*);
    Status (*make_queue)(Handle, std::uint32_t, std::uint32_t, void (*)(Status, Queue*, void*),
                         void*, std::uint32_t, std::uint32_t, Queue**);
    Status (*end_queue)(Queue*);
    Status (*keep_times)(Queue*, int);
    std::uint64_t (*read_index)(const Queue*);
    void (*set_write_index)(const Queue*, std::uint64_t);
    Status (*make_signal)(std::int64_t, std::uint32_t, const Handle*, Handle*);
    Status (*end_signal)(Handle);
    std::int64_t (*signal)(Handle);
    void (*set_signal)(Handle, std::int64_t);
    Status (*make_reader)(const void*, std::size_t, Handle*);
    Status (*make_program)(int, int, const char*, Handle*);
    Status (*load)(Handle, Handle, Handle, const char*, Handle*);
    Status (*freeze)(Handle, const char*);
    Status (*find)(Handle, const char*, const Handle*, Handle*);
    Status (*kernel_info)(Handle, int, void*);

    /// Whether the machine has the library with all of these.
    [[nodiscard]] bool open();
};

}  // namespace vw::physics
