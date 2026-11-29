#include "core/device/physical_device.hpp"

#include <vector>

#include "common/error.hpp"

namespace mash::vk {
    PhysicalDevice::PhysicalDevice(CreateInfo& info) {
        chooseDevice(info);
    }

    void PhysicalDevice::chooseDevice(CreateInfo& info) {
        uint32_t physicalDeviceCount = 0;

        MASH_VK_ASSERT(
            vkEnumeratePhysicalDevices(info.instance, &physicalDeviceCount, nullptr)
        );

        std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
        MASH_VK_ASSERT(
            vkEnumeratePhysicalDevices(info.instance, &physicalDeviceCount, physicalDevices.data())
        );

        for (VkPhysicalDevice currentDevice : physicalDevices) {
            VkPhysicalDeviceProperties properties{};
            vkGetPhysicalDeviceProperties(currentDevice, &properties);

            if (properties.apiVersion <= info.minimumAPIVersion) {
                continue;
            }

            // A discrete GPU is the most we can hope for so we just end it here if that's the case
            if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                vkDevice = currentDevice;
                break;
            }

            // if we find an integrated gpu, we'll select it but we keep searching in case there's
            // something better available
            if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) {
                vkDevice = currentDevice;
            }
        }

        if (vkDevice == VK_NULL_HANDLE) {
            throw std::runtime_error("No suitable GPU found");
        }
    }

    PhysicalDevice::operator VkPhysicalDevice() const {
        return vkDevice;
    }
}