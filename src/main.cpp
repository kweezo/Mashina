#include <print>

#include "window/window.hpp"

int main() {
    mash::Window::CreateInfo info {
        .width = 800,
        .height = 600,
        .title = "bindow"
    };

    mash::Window window = mash::Window(info);
}