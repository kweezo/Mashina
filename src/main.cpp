#include <print>

#include "core/mashina.hpp"

int main() {
    mash::Window::CreateInfo windowInfo {
        .width = 800,
        .height = 600,
        .title = "bindow"
    };

    mash::Mashina::CreateInfo mashinaInfo {
        .windowInfo = windowInfo
    };

    mash::Mashina m = mash::Mashina(mashinaInfo);
}