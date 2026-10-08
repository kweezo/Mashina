#include "memory/allocator/allocator.hpp"

#include "common/error.h"

#include <meta>

#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>

namespace mash::vk {
    Allocator::Allocator(CreateInfo& info) {
        createAllocator(info);
    }

    Allocator::Allocator(Allocator&& other) {
        this->vmaAllocator = other.vmaAllocator;

        other.vmaAllocator = std::nullopt;
    }

    void Allocator::operator=(Allocator&& other) {
        new(this) Allocator(std::forward<Allocator>(other));
    }

    Allocator::~Allocator() {
        if(vmaAllocator.has_value()) {
            vmaDestroyAllocator(vmaAllocator.value());
        }
    }

    void Allocator::createAllocator(CreateInfo& info) {
        // TODO set all the fun flags
        //https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/group__group__init.html#ga4f87c9100d154a65a4ad495f7763cf7c
        VmaAllocatorCreateInfo allocatorInfo{};
        allocatorInfo.instance = info.instance;
        allocatorInfo.physicalDevice = info.physicalDevice;
        allocatorInfo.device = info.device;
        allocatorInfo.vulkanApiVersion = info.vulkanAPIVersion;

        // We have to to inform the optional it "exists" before using it, this snippet is kinda dumb
        vmaAllocator.emplace();
        MASH_VK_ASSERT(
            vmaCreateAllocator(&allocatorInfo, &vmaAllocator.value())
        );
    }
}