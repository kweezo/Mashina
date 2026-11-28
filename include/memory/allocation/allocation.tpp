#ifndef __INTELLISENSE__

template<class T>
Allocation::Allocation(const CreateInfo<T>& info, const Allocator& allocator) {
    this->vmaAllocator = allocator.getAllocator();
}

void* Allocation::mapMem() {
    void* data = nullptr;
    MASH_VK_ASSERT(
        vmaMapMemory(vmaAllocator, vmaAllocation, &data)
    );

    return data;
}

void Allocation::unmapMem() {
    vmaUnmapMemory(vmaAllocator, vmaAllocation);
}

template<class T>
VmaAllocationCreateInfo Allocation::getAllocationCreateInfo(const CreateInfo<T>& info) {
    // why the fuck is unsigned int at requiredFlags for 0 not implicit??????
    bool hostLocal = std::to_underlying(info.memType & Flags::HOST_LOCAL);
    return (VmaAllocationCreateInfo){
        .flags = std::to_underlying((info.memType & Flags::SEQ_WRITE) | (info.memType & Flags::RANDOM_ACCESS)),
        .usage = hostLocal ? VMA_MEMORY_USAGE_AUTO_PREFER_HOST : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
    };
}
    

#endif