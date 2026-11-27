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

            class LayerManager {
                public:
                    struct CreateInfo {
                        bool enableValidation;
                    };

                    LayerManager() = default;
                    LayerManager(const CreateInfo& info);

                    std::vector<std::string> getSupportedLayers() const;

                private:
                    void findSupportedLayers(const CreateInfo& info);

                    std::vector<std::string> supportedLayers;

                    static constexpr std::string_view BASE_VALIDATION_LAYER_NAME = "VK_LAYER_KHRONOS_validation";
            };

            struct CreateInfo {
                ExtensionManager& extensionManager;
                LayerManager& layerManager;

                uint32_t apiVersion;

                // pNext member of VkInstanceCreateInfo
                void* pNext;
            };

            Instance();
            Instance(const CreateInfo& info);

            Instance(Instance&) = delete;

            Instance(Instance&&);
            void operator=(Instance&&);

            operator VkInstance() const;

            ~Instance();

            const ExtensionManager& getExtensionManager() const;
            const LayerManager& getLayerManager() const;
        private:
            void createVkInstance(const CreateInfo& info);

            VkInstance vkInstance;

            ExtensionManager extensionManager;
            LayerManager layerManager;

    };
}