#ifndef __INTELLISENSE__

template<class T>
Allocation::Allocation(const CreateInfo<T>& info) {
}

void* Allocation::mapMem() {
    void* data = nullptr;
    MASH_VK_ASSERT(
        vmaMapMemory(vmaAllocator, vmaAllocation, &data)
    );

    return data;
}


    constexpr auto operator|(vk::Allocation::Flags a, vk::Allocation::Flags b) {
        return to_underlying_wrapper(a) | to_underlying_wrapper(b);
    }
template<class T>
VmaAllocationCreateInfo Allocation::getAllocationCreateInfo(const CreateInfo<T>& info) {
    // why the fuck is unsigned int at requiredFlags for 0 not implicit??????

    bool hostLocal = info.memType & Flags::HOST_LOCAL;
    bool hostVisible = info.memType & Flags::HOST_VISIBLE;

    return {
        .flags = (info.memType & Flags::SEQ_WRITE) | (info.memType & Flags::RANDOM_ACCESS),
        .usage = hostLocal ? VMA_MEMORY_USAGE_AUTO_PREFER_HOST : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        .requiredFlags = hostVisible ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT : 0u
    };
}
    

#endif