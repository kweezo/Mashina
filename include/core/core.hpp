#pragma once

#include "core/instance/instance.hpp"
#include "core/device/physical_device.hpp"
#include "core/device/device.hpp"
#include "core/debug/debug_messenger.hpp"

#include "memory/allocator/allocator.hpp"

#include "window/window.hpp"

namespace mash::vk {
    class Core {
        public:
            static constexpr uint32_t VK_API_VERSION = VK_API_VERSION_1_3;

            struct CreateInfo {
                Window& window;
            };

            Core(const CreateInfo& info);

            Core(Core&) = delete;
            Core(Core&&) = delete;

            Instance& getInstance();
            Device& getDevice();
            PhysicalDevice& getPhysicalDevice();

        private:
            void createInstance(const CreateInfo& info);
            void createDebugMessenger();
            void createDevice();

            Instance instance;
            DebugMessenger debugMessenger;

            PhysicalDevice physicalDevice;
            Device device;
    };
}