#pragma once

#include "core/instance/instance.hpp"

#include <string_view>

#include <vulkan/vulkan.h>

namespace mash::vk {
    class DebugMessenger {
        public:
            struct CreateInfo {
                Instance& instance;
            };

            DebugMessenger() = default;
            DebugMessenger(CreateInfo& info);

            DebugMessenger(DebugMessenger&) = delete;

            DebugMessenger(DebugMessenger&&);
            void operator=(DebugMessenger&&);

            ~DebugMessenger();

            static std::string_view getRequiredExtName();
            static VkDebugUtilsMessengerCreateInfoEXT getVkCreateInfo();
        private:
            static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
                VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                const VkDebugUtilsMessengerCallbackDataEXT*, void* pData);

            void createMessenger();

            VkDebugUtilsMessengerEXT vkDebugMessenger;

            Instance* instance;
    };
}