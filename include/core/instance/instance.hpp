#pragma once

#include <span>
#include <vector>
#include <string>

#include <vulkan/vulkan.h>


namespace mash::vk {
    class Instance {
        public:
            class ExtensionManager {
                public:
                    struct CreateInfo {
                        std::span<std::string_view> requiredExtensions;
                        std::span<std::string_view> optionalExtensions;
                    };

                    ExtensionManager() = default;
                    ExtensionManager(const CreateInfo& info);

                    std::vector<std::string> getSupportedExtensions() const;
                private:
                    void findSupportedExtensions(const CreateInfo& info);

                    std::vector<std::string> supportedExtensions;
            };

            struct CreateInfo {
                ExtensionManager extensionManager;
            };

            Instance();
            Instance(CreateInfo& info);

            Instance(Instance&) = delete;

            Instance(Instance&&);
            void operator=(Instance&&);

            operator VkInstance() const;

            ~Instance();
        private:
            void createVkInstance(const ExtensionManager& extensionManager);

            VkInstance vkInstance;

    };
}