#include "memory/allocator/allocator.hpp"

#include "common/error.hpp"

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

    void Allocator::createAllocator(const CreateInfo& info) {
        // TODO set all the fun flags
        //https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/group__group__init.html#ga4f87c9100d154a65a4ad495f7763cf7c
        VmaAllocatorCreateInfo allocatorInfo{};
        allocatorInfo.instance = info.instance;
        allocatorInfo.physicalDevice = info.physicalDevice;
        allocatorInfo.device = info.device;
        allocatorInfo.vulkanApiVersion = info.vulkanAPIVersion;
        allocatorInfo.flags = extensionsToFlag(info.enabledExtensions);

        // We have to to inform the optional it "exists" before using it, this snippet is kinda dumb
        vmaAllocator.emplace();
        MASH_VK_ASSERT(
            vmaCreateAllocator(&allocatorInfo, &vmaAllocator.value())
        );
    }

    VmaAllocator Allocator::getAllocator() const {
        if (vmaAllocator.has_value()) {
            return vmaAllocator.value();
        }

        throw std::runtime_error("Tried to retrieve a non-existent allocator");
    }

#ifndef __INTELLISENSE__

    // all of this is horrible design i know but honestly i really wanted to use reflection
    VmaAllocatorCreateFlags Allocator::extensionsToFlag(const std::span<std::string_view> loadedExtensions) const {
        static constexpr std::span<const std::meta::info> members = std::define_static_array(
            std::meta::static_data_members_of(^^VmaExtensions, std::meta::access_context::unchecked()));

        VmaAllocatorCreateFlags flags = static_cast<VmaAllocatorCreateFlagBits>(0);

        template for (constexpr std::meta::info info : members) {
            VmaExtensions::Extension currExt = std::meta::extract<VmaExtensions::Extension>(info);

            for (const std::string_view& loadedExtension : loadedExtensions) {
                if (loadedExtension == currExt.name) {
                        flags |= currExt.flag;
                        break;
                }
            }

            if (flags & currExt.flag) {
                break;
            }
        }

        return flags;
    }
#endif

}
