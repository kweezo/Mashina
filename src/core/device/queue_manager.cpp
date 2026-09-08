#include "core/device/device.hpp"

#include "common/error.h"

#include <ranges>
#include <cmath>

namespace mash::vk {
    Device::QueueManager::QueueManager(CreateInfo& info) {
        selectQueues(info);
    }

    void Device::QueueManager::selectQueues(CreateInfo& info) {
        uint32_t propertyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(info.physicalDevice, &propertyCount, nullptr);

        std::vector<VkQueueFamilyProperties> properties(propertyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(info.physicalDevice, &propertyCount, properties.data());

        // "property" is technically incorrect here but eh
        for (auto const& [i, property] : std::views::enumerate(properties)) {
            if(property.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                graphicsQueueGroup.queueFamilyIndex = i;
                graphicsQueueGroup.properties = property;
            } else if (property.queueFlags & VK_QUEUE_TRANSFER_BIT) {
                transferQueueGroup = (QueueGroup) {
                    .properties = property,
                    .queueFamilyIndex = static_cast<uint32_t>(i)
                };
            }
        }
    }

    Device::QueueManager::CreateInfoGroup Device::QueueManager::getQueueCreateInfos() {
        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos = {
            createQueueCreateInfo(graphicsQueueGroup)
        };

        if (transferQueueGroup.has_value()) {
            queueCreateInfos.emplace_back(
                createQueueCreateInfo(transferQueueGroup.value())
            );
        }

        // bit of a roundabout way of doing this for only 2 queue families but it's
        // in case I want to add more
        uint32_t maxQueueCount = 0;
        for (const VkDeviceQueueCreateInfo& createInfo : queueCreateInfos) {
            maxQueueCount = std::max(createInfo.queueCount, maxQueueCount);
        }

        std::vector<float> priorities(maxQueueCount, 1.0f);
        for (VkDeviceQueueCreateInfo& createInfo : queueCreateInfos) {
            createInfo.pQueuePriorities = priorities.data();
        }

        return {
            .createInfos = queueCreateInfos,
            .priorirites = std::move(priorities)
        };
    }

    VkDeviceQueueCreateInfo Device::QueueManager::createQueueCreateInfo (const QueueGroup& group) {
        VkDeviceQueueCreateInfo queueInfo {
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = group.queueFamilyIndex,
            .queueCount = group.properties.queueCount,
            .pQueuePriorities = nullptr
        };

        return queueInfo;
    }

    void Device::QueueManager::retrieveQueues(const Device& device) {
        retrieveQueuesForGroup(graphicsQueueGroup, device);

        if(transferQueueGroup.has_value()) {
            retrieveQueuesForGroup(transferQueueGroup.value(), device);
        }
    }

    void Device::QueueManager::retrieveQueuesForGroup(QueueGroup& group, const Device& device) {
        group.queues.resize(group.properties.queueCount);

        for (uint32_t i = 0; i < group.properties.queueCount; i++) {
            vkGetDeviceQueue(device, group.queueFamilyIndex, i, &group.queues[i]);
        }
    }
}