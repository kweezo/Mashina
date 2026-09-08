#include "core/mashina.hpp"

namespace mash {
    Mashina::Mashina(CreateInfo& info): window(info.windowInfo), instance() {
        createInstance();
        createDebugMessenger();
        createDevice();
    }

    // TODO move the vulkan shit into a vulkan core class or something, ts too much
    void Mashina::createInstance() {
        std::vector<std::string_view> glfwExtensions = window.getRequiredInstanceExtensions();
        std::vector<std::string_view> optionalExtensions = { vk::DebugMessenger::getRequiredExtName() };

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
            .pNext = static_cast<void*>(&vkDebugMessengerInfo)
        };

        instance = vk::Instance(instanceInfo);
    }

    void Mashina::createDebugMessenger() {
        vk::DebugMessenger::CreateInfo messengerInfo{
            .instance = instance
        };

        debugMessenger = vk::DebugMessenger(messengerInfo);
    }

    void Mashina::createDevice() {
        vk::PhysicalDevice::CreateInfo physicalDeviceInfo {
            .instance = instance,
            .minimumAPIVersion = VK_MAKE_API_VERSION(0, 1, 4, 0)
        };

        physicalDevice = vk::PhysicalDevice(physicalDeviceInfo);

        vk::Device::CreateInfo deviceInfo {
            .instance = instance,
            .physicalDevice = physicalDevice
        };

        device = vk::Device(deviceInfo);
    }
}