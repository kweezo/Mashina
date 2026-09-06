#pragma once

#include "window/window.hpp"

namespace mash {
    class Mashina {
        public:
            struct MashinaInfo {
                Window::CreateInfo& windowInfo;
            };

            Mashina(MashinaInfo& info);

            Mashina(Mashina&) = delete;
            Mashina(Mashina&&) = delete; // TODO, can/should it be moved
        private:

            Window window;
    };
}