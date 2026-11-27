#include "core/core.hpp"

#include <ranges>

namespace mash::vk {

    Core::Core(const CreateInfo& info) {
        createInstance(info);
        createDebugMessenger();
        createDevice();
    }

    // TODO move the vulkan shit into a vulkan core class or something, ts too much
    void Core::createInstance(const CreateInfo& info) {
        std::vector<std::string_view> glfwExtensions = info.window.getRequiredInstanceExtensions();
        std::vector<std::string_view> optionalExtensions = { vk::DebugMessenger::getRequiredExtName() };
        optionalExtensions.insert_range(
           optionalExtensions.end(), vk::Allocator::getPreferredExtensions()
        );

        vk::Instance::ExtensionManager::CreateInfo extManagerInfo{};
        extManagerInfo.requiredExtensions = glfwExtensions;
        extManagerInfo.optionalExtensions = optionalExtensions;

        vk::Instance::ExtensionManager extensionManager = vk::Instance::ExtensionManager(extManagerInfo);

        vk::Instance::LayerManager::CreateInfo layerManagerInfo{};
        layerManagerInfo.enableValidation = true; // TODO make configurable

        vk::Instance::LayerManager layerManager = vk::Instance::LayerManager(layerManagerInfo);

        VkDebugUtilsMessengerCreateInfoEXT vkDebugMessengerInfo = vk::DebugMessenger::getVkCreateInfo();

        vk::Instance::CreateInfo instanceInfo {
            .extensionManager = extensionManager,
            .layerManager = layerManager,
            .apiVersion = VK_API_VERSION,
            .pNext = static_cast<void*>(&vkDebugMessengerInfo)
        };

        instance = vk::Instance(instanceInfo);
    }

    void Core::createDebugMessenger() {
        vk::DebugMessenger::CreateInfo messengerInfo{
            .instance = instance
        };

        debugMessenger = vk::DebugMessenger(messengerInfo);
    }

    void Core::createDevice() {
        vk::PhysicalDevice::CreateInfo physicalDeviceInfo {
            .instance = instance,
            .minimumAPIVersion = VK_API_VERSION
        };

        physicalDevice = vk::PhysicalDevice(physicalDeviceInfo);

        vk::Device::CreateInfo deviceInfo {
            .instance = instance,
            .physicalDevice = physicalDevice
        };

        device = vk::Device(deviceInfo);
    }

    Device& Core::getDevice() {
        return device;
    }

    Instance& Core::getInstance() {
        return instance;
    }

    PhysicalDevice& Core::getPhysicalDevice() {
        return physicalDevice;
    }
}
