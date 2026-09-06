#include <print>

#include "core/mashina.hpp"

int main() {
    mash::Window::CreateInfo info {
        .width = 800,
        .height = 600,
        .title = "bindow"
    };

    mash::Mashina m = mash::Mashina();
    m.createWindow(info);
}