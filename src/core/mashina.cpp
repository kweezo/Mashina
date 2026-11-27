#include "core/mashina.hpp"

namespace mash {
    Mashina::Mashina(CreateInfo& info): window(info.windowInfo), core({window}) {

    }

    vk::Core& Mashina::getCore() {
        return core;
    }
}