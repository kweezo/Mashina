#include "core/instance/instance.hpp"

#include "common/error.hpp"
#include "common/log.hpp"

#include <algorithm>
#include <cstring>

namespace mash::vk {
    Instance::LayerManager::LayerManager(const CreateInfo& info): supportedLayers() {
        if(info.enableValidation) {
            findSupportedLayers(info);
        }
    }

    void Instance::LayerManager::findSupportedLayers(const CreateInfo& info) {
        uint32_t supportedLayerCount = 0;
        MASH_VK_ASSERT(
            vkEnumerateInstanceLayerProperties(&supportedLayerCount, nullptr)
        );

        std::vector<VkLayerProperties> availableLayers(supportedLayerCount);
        MASH_VK_ASSERT(
            vkEnumerateInstanceLayerProperties(&supportedLayerCount, availableLayers.data())
        );

        if (
            std::find_if(
                availableLayers.begin(), availableLayers.end(),
                [](VkLayerProperties layer) { return strcmp(layer.layerName, BASE_VALIDATION_LAYER_NAME.data()) == 0; }
            ) != availableLayers.end()
        ) {
            supportedLayers.emplace_back(BASE_VALIDATION_LAYER_NAME);
        } else {
            log_warn("Missing validation layer: {}", BASE_VALIDATION_LAYER_NAME);
        }
    }

    std::vector<std::string> Instance::LayerManager::getSupportedLayers() const {
        return supportedLayers;
    }
}