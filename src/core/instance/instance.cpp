#include "core/instance/instance.hpp"

#include "common/error.hpp"

#include <ranges>

namespace mash::vk {

    Instance::Instance(): vkInstance() {

    }

    Instance::Instance(const CreateInfo& info):
     vkInstance(), extensionManager(info.extensionManager), layerManager(info.layerManager) {
        createVkInstance(info);
    }

    Instance::Instance(Instance&& other) {
        this->vkInstance = other.vkInstance;

        other.vkInstance = VK_NULL_HANDLE;
    }

    void Instance::operator=(Instance&& other) {
        new(this) Instance(std::forward<Instance>(other));
    }

    Instance::operator VkInstance() const {
        return vkInstance;
    }

    Instance::~Instance() {
        if (vkInstance) {
            vkDestroyInstance(vkInstance, nullptr);
        }
    }

    void Instance::createVkInstance(const CreateInfo& info) {
        VkInstanceCreateInfo instanceInfo{};
        instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceInfo.pApplicationInfo = nullptr; // TODO FIND A CLEAN WAY TO PARSE THIS

        std::vector<std::string> supportedExtensions = extensionManager.getSupportedExtensions();

        std::vector<const char*> supportedExtensionsCString(
            std::from_range,
            supportedExtensions |
            std::views::transform([](const std::string& ext) { return ext.c_str(); })
        );

        std::vector<std::string> supportedLayers = layerManager.getSupportedLayers();

        std::vector<const char*> supportedLayersCString(
            std::from_range,
            supportedLayers |
            std::views::transform([](const std::string& layer) { return layer.c_str(); })
        );

        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.apiVersion = info.apiVersion;


        instanceInfo.enabledExtensionCount = supportedExtensionsCString.size();
        instanceInfo.ppEnabledExtensionNames = supportedExtensionsCString.data();

        instanceInfo.enabledLayerCount = supportedLayersCString.size();
        instanceInfo.ppEnabledLayerNames = supportedLayersCString.data();

        instanceInfo.pApplicationInfo = &appInfo;

        instanceInfo.pNext = info.pNext;

        MASH_VK_ASSERT(
            vkCreateInstance(&instanceInfo, nullptr, &vkInstance)
        );
    }

    const Instance::ExtensionManager& Instance::getExtensionManager() const {
        return extensionManager;
    }

    const Instance::LayerManager& Instance::getLayerManager() const {
        return layerManager;
    }
}
