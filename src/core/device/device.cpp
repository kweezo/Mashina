#include "core/device/device.hpp"

#include "common/error.hpp"

namespace mash::vk {
    Device::Device(CreateInfo& info): queueManager(), vkDevice() {
        QueueManager::CreateInfo queuePickerInfo = {
            .physicalDevice = info.physicalDevice
        };
        queueManager = QueueManager(queuePickerInfo);
        createDevice(info);

        queueManager.retrieveQueues(*this);
    }

    Device::Device(Device&& other) {
        this->vkDevice = other.vkDevice;
        this->queueManager = other.queueManager;

        other.vkDevice = VK_NULL_HANDLE;
        other.queueManager = {};
    }

    void Device::operator=(Device&& other) {
        new(this) Device(std::forward<Device>(other));
    }

    Device::~Device() {
        if (!vkDevice) {
            return;
        }

        vkDestroyDevice(vkDevice, nullptr);
    }

    void Device::createDevice(CreateInfo& info) {
        QueueManager::CreateInfoGroup createInfoGroup = queueManager.getQueueCreateInfos();

        VkDeviceCreateInfo deviceInfo = {
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .queueCreateInfoCount = static_cast<uint32_t>(createInfoGroup.createInfos.size()),
            .pQueueCreateInfos = createInfoGroup.createInfos.data(),
            .enabledLayerCount = 0,
            .enabledExtensionCount = 0,
        };

        MASH_VK_ASSERT(
            vkCreateDevice(info.physicalDevice, &deviceInfo, nullptr, &vkDevice)
        );
    }

    uint32_t Device::getQeueueFamilyIndex(VkQueueFlags flags) {
        return queueManager.getQeueueFamilyIndex(flags);
    }

    std::span<VkQueue> Device::getQueueFamilyQueues(VkQueueFlags flags) {
        return queueManager.getQueueFamilyQueues(flags);
    }

    Device::operator VkDevice() const {
        return vkDevice;
    }
}