#include "core/mashina.hpp"

namespace mash {
    Mashina::Mashina(): window() {

    }

    void Mashina::createWindow(Window::CreateInfo info) {
        window = Window(info);
    }

}