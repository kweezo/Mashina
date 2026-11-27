#pragma once

#include "core/instance/instance.hpp"
#include "core/device/device.hpp"
#include "core/device/physical_device.hpp"

#include <optional>
#include <array>
#include <string_view>
#include <tuple>
#include <meta>

#include <vk_mem_alloc.h>
 
namespace mash::vk {
    class Allocator {
        private:
            static constexpr size_t EXTENSION_COUNT = 8;
        public:
            struct CreateInfo {
                Instance& instance;
                Device& device;
                PhysicalDevice& physicalDevice;
                uint32_t vulkanAPIVersion;
                std::span<std::string_view> enabledExtensions;
            };

            Allocator() = default;
            Allocator(CreateInfo& info);

            Allocator(Allocator&) = delete;

            Allocator(Allocator&&);
            void operator=(Allocator&&);

            ~Allocator();

            static constexpr std::vector<std::string_view> getPreferredExtensions();
            VmaAllocator getAllocator() const;

        private:
            void createAllocator(const CreateInfo& info);

            VmaAllocatorCreateFlags extensionsToFlag(const std::span<std::string_view> loadedExtensions) const;
            static consteval std::span<const char* const> getPreferredExtensionsInternal();

            std::optional<VmaAllocator> vmaAllocator;

            struct VmaExtensions {
                struct Extension {
                    const char* name; // can't use string_view because it has to be a structural type, fuck my chud life
                    VmaAllocatorCreateFlagBits flag;
                };

#ifndef __INTELLISENSE__
                
                //this genuinely makes me want to end my life
                static constexpr Extension DEDICATED_ALLOCATION = {std::define_static_string("VK_KHR_dedicated_allocation"), VMA_ALLOCATOR_CREATE_KHR_DEDICATED_ALLOCATION_BIT};
                static constexpr Extension BIND_MEMORY2 = {std::define_static_string("VK_KHR_bind_memory2"), VMA_ALLOCATOR_CREATE_KHR_BIND_MEMORY2_BIT};
                static constexpr Extension MAINTENANCE4 = {std::define_static_string("VK_KHR_maintenance4"), VMA_ALLOCATOR_CREATE_KHR_MAINTENANCE4_BIT};
                static constexpr Extension MAINTENANCE5 = {std::define_static_string("VK_KHR_maintenance5"), VMA_ALLOCATOR_CREATE_KHR_MAINTENANCE5_BIT};
                static constexpr Extension MEMORY_BUDGET = {std::define_static_string("VK_EXT_memory_budget"), 	VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT};
                static constexpr Extension MEMORY_PRIORITY = {std::define_static_string("VK_EXT_memory_priority"), VMA_ALLOCATOR_CREATE_EXT_MEMORY_PRIORITY_BIT};

#endif

            };
    };

    #include "allocator.tpp"
}
