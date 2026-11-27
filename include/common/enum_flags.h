#pragma once

#include <type_traits>
#include <utility>

namespace mash {

    template<typename T>
    concept EnumFlag = 
    (std::is_enum_v<T> && requires(T e) {
        enable_enum_flag(e);
    }) ||
    std::is_integral_v<T>;

    template<EnumFlag T>
    constexpr auto to_underlying_wrapper(T a) {
        if constexpr(std::is_integral_v<T>) {
            return a;
        } else {
            return std::to_underlying(a);
        }
    }
    
    template<EnumFlag T>
    constexpr auto operator|(T a, T b) {
        return to_underlying_wrapper(a) | to_underlying_wrapper(b);
    }

    template<EnumFlag T>
    constexpr auto operator&(T a, T b) {
        return to_underlying_wrapper(a) & to_underlying_wrapper(b);
    }
}