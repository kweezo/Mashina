#pragma once

#include "window/window.hpp"
#include "core/instance/instance.hpp"

namespace mash {
    class Mashina {
        public:
            struct CreateInfo {
                Window::CreateInfo& windowInfo;
            };

            Mashina(CreateInfo& info);

            Mashina(Mashina&) = delete;
            Mashina(Mashina&&) = delete; // TODO, can/should it be moved
        private:
            Window window;
            vk::Instance instance;

            void createInstance();
    };
}