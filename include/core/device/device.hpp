#pragma once

#include "core/instance/instance.hpp"
#include "core/device/physical_device.hpp"

#include <vector>
#include <optional>
#include <tuple>

#include <vulkan/vulkan.h>

namespace mash::vk {
    class Device {
        class QueueManager {
            public:
                struct CreateInfo {
                    PhysicalDevice& physicalDevice;
                };

                struct QueueGroup { // TODO should this be public?
                    VkQueueFamilyProperties properties;
                    std::vector<VkQueue> queues;
                    uint32_t queueFamilyIndex;
                };

                struct CreateInfoGroup {
                    std::vector<VkDeviceQueueCreateInfo> createInfos;
                    std::vector<float> priorirites;
                };

                QueueManager() = default;
                QueueManager(CreateInfo& info);

                void retrieveQueues(const Device& device);

                CreateInfoGroup getQueueCreateInfos();

                uint32_t getQeueueFamilyIndex(VkQueueFlags flags);
                const std::span<VkQueue> getQueueFamilyQueues(VkQueueFlags flags);
                
            private:

                QueueGroup& getQueueGroup(VkQueueFlags flags);

                void selectQueues(CreateInfo& info);
                void retrieveQueuesForGroup(QueueGroup& group, const Device& device);

                // does not include queue priorities, also dogshit name but I digress
                VkDeviceQueueCreateInfo createQueueCreateInfo(const QueueGroup& group);

                QueueGroup graphicsQueueGroup;

                //Only if dedicated transfer queues are present
                std::optional<QueueGroup> transferQueueGroup;
        };

        public:
            static constexpr size_t PRIMARY_QUEUE_INDEX = 0;

            struct CreateInfo {
                Instance& instance;
                PhysicalDevice& physicalDevice;
            };

            Device() = default;
            Device(CreateInfo& info);

            Device(Device&) = delete;

            Device(Device&&);
            void operator=(Device&&);

            ~Device();

            operator VkDevice() const;

            uint32_t getQeueueFamilyIndex(VkQueueFlags flags);
            std::span<VkQueue> getQueueFamilyQueues(VkQueueFlags flags);
        private:
            void createDevice(CreateInfo& info);

            QueueManager queueManager;
            VkDevice vkDevice;
    };
}