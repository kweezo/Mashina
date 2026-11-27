#pragma once

#include "window/window.hpp"
#include "core/core.hpp"

namespace mash {
    class Mashina {
        public:
            struct CreateInfo {
                Window::CreateInfo& windowInfo;
            };

            Mashina(CreateInfo& info);

            Mashina(Mashina&) = delete;
            Mashina(Mashina&&) = delete; // IS NOT ALLOWED TO MOVE

            vk::Core& getCore();
        private:
            Window window;
            vk::Core core;
    };
}