#include "core/instance/instance.hpp"

#include "common/error.h"

#include <ranges>

namespace mash::vk {

    Instance::Instance(): vkInstance() {

    }

    Instance::Instance(CreateInfo& info): vkInstance() {
        createVkInstance(info.extensionManager);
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

    void Instance::createVkInstance(const ExtensionManager& extensionManager) {
        VkInstanceCreateInfo instanceInfo{};
        instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceInfo.pApplicationInfo = nullptr; // TODO FIND A CLEAN WAY TO PARSE THIS

        std::vector<std::string> supportedExtensions = extensionManager.getSupportedExtensions();

        std::vector<const char*> supportedExtensionsCString(
            std::from_range,
            supportedExtensions |
            std::views::transform([](const std::string& ext) { return ext.c_str(); })
        );

        instanceInfo.enabledExtensionCount = supportedExtensionsCString.size();
        instanceInfo.ppEnabledExtensionNames = supportedExtensionsCString.data();

        instanceInfo.enabledLayerCount = 0; // TODO

        MASH_VK_ASSERT(
            vkCreateInstance(&instanceInfo, nullptr, &vkInstance)
        );
    }
}
