#include "Hsa.hpp"

#ifndef _WIN32
#include <dlfcn.h>
#endif

namespace vw::physics {

bool Hsa::open() {
#ifdef _WIN32
    return false;
#else
    auto* library = dlopen("libhsa-runtime64.so.1", RTLD_NOW | RTLD_LOCAL);
    if (library == nullptr) {
        return false;
    }
    const auto get = [library](auto& call, const char* name) {
        call = reinterpret_cast<std::remove_reference_t<decltype(call)>>(dlsym(library, name));
        return call != nullptr;
    };
    return get(init, "hsa_init") && get(each_agent, "hsa_iterate_agents") &&
           get(agent_info, "hsa_agent_get_info") &&
           get(each_pool, "hsa_amd_agent_iterate_memory_pools") &&
           get(pool_info, "hsa_amd_memory_pool_get_info") &&
           get(take, "hsa_amd_memory_pool_allocate") &&
           get(give_back, "hsa_amd_memory_pool_free") &&
           get(allow, "hsa_amd_agents_allow_access") && get(make_queue, "hsa_queue_create") &&
           get(end_queue, "hsa_queue_destroy") &&
           get(keep_times, "hsa_amd_profiling_set_profiler_enabled") &&
           get(read_index, "hsa_queue_load_read_index_scacquire") &&
           get(set_write_index, "hsa_queue_store_write_index_screlease") &&
           get(make_signal, "hsa_signal_create") && get(end_signal, "hsa_signal_destroy") &&
           get(signal, "hsa_signal_load_scacquire") &&
           get(set_signal, "hsa_signal_store_screlease") &&
           get(make_reader, "hsa_code_object_reader_create_from_memory") &&
           get(make_program, "hsa_executable_create_alt") &&
           get(load, "hsa_executable_load_agent_code_object") &&
           get(freeze, "hsa_executable_freeze") &&
           get(find, "hsa_executable_get_symbol_by_name") &&
           get(kernel_info, "hsa_executable_symbol_get_info") && init() == 0;
#endif
}

}  // namespace vw::physics
