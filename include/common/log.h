#pragma once

#include <print>

namespace mash {
    template< class... Args >
    void log_info(std::format_string<Args...> fmt, Args&&... args) {
        std::print("[LOG] ");
        std::println(fmt, std::forward<Args>(args)...);
    }

    template< class... Args >
    void log_warn(std::format_string<Args...> fmt, Args&&... args) {
        std::print("\e[0;33m[WARN] \e[0;37m");
        std::println(fmt, std::forward<Args>(args)...);
    }

    template< class... Args >
    void log_err(std::format_string<Args...> fmt, Args&&... args) {
        std::print("\e[0;31m[ERR] \e[0;37m");
        std::println(fmt, std::forward<Args>(args)...);
    }
}