#include "core/instance/instance.hpp"

#include "common/error.hpp"

#include <cstring>
#include <ranges>
#include <algorithm>

namespace mash::vk {
    Instance::ExtensionManager::ExtensionManager(const Instance::ExtensionManager::CreateInfo& info) {
        findSupportedExtensions(info);
    }

    void Instance::ExtensionManager::findSupportedExtensions(const CreateInfo& info) {
        std::vector<VkExtensionProperties> availableExtensions = {};

        uint32_t availableExtensionCount = 0;
        MASH_VK_ASSERT(
            vkEnumerateInstanceExtensionProperties(nullptr, &availableExtensionCount, nullptr)
        );

        availableExtensions.resize(availableExtensionCount);

        MASH_VK_ASSERT(
            vkEnumerateInstanceExtensionProperties(nullptr, &availableExtensionCount, availableExtensions.data())
        );

        supportedExtensions.reserve(info.requiredExtensions.size() + info.optionalExtensions.size());


        // Placing the lambda outside makes this a tad hacky but DRY is more important
        // although it requires us to use this helper variable
        std::string_view currentTargetExtension = "";
        auto compareFunc = [&](VkExtensionProperties& properties) {
            if (strcmp(currentTargetExtension.data(), properties.extensionName)) {
                return false;
            }

            return true;
        };

        // Sift through all the available extensions, if any of the required ones arent found just throw
        for (const std::string_view& extension : info.requiredExtensions) {
            currentTargetExtension = extension;

            if (std::find_if(availableExtensions.begin(), availableExtensions.end(), compareFunc)
                == availableExtensions.end()) {
                    throw std::runtime_error((std::string)"Required instance extension " + extension.data() + " not present");
                }
        }
        // we load all the extensions that will be used into supported extensions
        supportedExtensions.append_range(
            info.requiredExtensions |
            std::views::transform([](std::string_view strView) { return std::string(strView); } )
        );

        // dito but don't throw (wow)
        for (const std::string_view& extension : info.optionalExtensions) {
            currentTargetExtension = extension;

            if (std::find_if(availableExtensions.begin(), availableExtensions.end(), compareFunc)
                != availableExtensions.end()) {
                    supportedExtensions.emplace_back(currentTargetExtension);
                }
        }
    }

    std::vector<std::string> Instance::ExtensionManager::getSupportedExtensions() const {
        return supportedExtensions;
    }
}