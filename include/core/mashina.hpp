#pragma once

#include "window/window.hpp"

namespace mash {
    class Mashina {
        public:
            Mashina();

            Mashina(Mashina&) = delete;
            Mashina(Mashina&&) = delete; // TODO, can/should it be moved

            void createWindow(Window::CreateInfo info);
        private:
            Window window;
    };
}