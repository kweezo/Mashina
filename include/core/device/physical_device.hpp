#pragma once

#include "core/instance/instance.hpp"

#include <vulkan/vulkan.h>

namespace mash::vk {
    class PhysicalDevice {
        public:
            struct CreateInfo {
                Instance& instance;
                uint32_t minimumAPIVersion;
            };

            PhysicalDevice() = default;
            PhysicalDevice(CreateInfo& info);

            operator VkPhysicalDevice() const;

        private:
            void chooseDevice(CreateInfo& info);

            VkPhysicalDevice vkDevice;
    };
}