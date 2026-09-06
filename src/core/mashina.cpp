#include "core/mashina.hpp"

namespace mash {
    Mashina::Mashina(CreateInfo& info): window(info.windowInfo), instance() {
        createInstance();
    }

    void Mashina::createInstance() {
        std::vector<std::string_view> glfwExtensions = window.getRequiredInstanceExtensions();

        vk::Instance::ExtensionManager::CreateInfo extManagerInfo{};
        extManagerInfo.requiredExtensions = std::span<std::string_view>(glfwExtensions.begin(), glfwExtensions.end());

        vk::Instance::ExtensionManager extManager = vk::Instance::ExtensionManager(extManagerInfo);

        vk::Instance::CreateInfo instanceInfo{};
        instanceInfo.extensionManager = extManager;

        instance = vk::Instance(instanceInfo);
    }
}