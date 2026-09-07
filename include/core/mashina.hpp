#pragma once

#include "window/window.hpp"
#include "core/instance/instance.hpp"
#include "core/debug/debug_messenger.hpp"

namespace mash {
    class Mashina {
        public:
            struct CreateInfo {
                Window::CreateInfo& windowInfo;
            };

            Mashina(CreateInfo& info);

            Mashina(Mashina&) = delete;
            Mashina(Mashina&&) = delete; // IS NOT ALLOWED TO MOVE
        private:
            Window window;
            vk::Instance instance;
            vk::DebugMessenger debugMessenger;

            void createInstance();
            void createDebugMessenger();
    };
}