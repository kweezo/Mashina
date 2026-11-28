#pragma once

#include <type_traits>
#include <utility>

namespace mash {

    constexpr bool enable_enum_flag(void);
    // do this for all sub-namespacs or the enable_enum_flag in the concept below might go underclared
    // therefore SFINAE can't kick in 
    namespace vk{
        constexpr bool enable_enum_flag(void);
    }

    template<typename T>
    concept EnumFlag = 
    (std::is_enum_v<T> &&
    (
        requires(T e) {
            enable_enum_flag(e);
        } ||
        requires (T e) {
            vk::enable_enum_flag(e);
        }
    )) ||
    std::is_integral_v<T>;

    template<EnumFlag T>
    constexpr auto to_underlying_wrapper(T a) {
        if constexpr(std::is_integral_v<T>) {
            return a;
        } else {
            return std::to_underlying(a);
        }
    }
}
// this has to be in a global namespace because ADL doesn't work reliably
// due to sub-namespaces fucking it up
// for example it fails on mash::vk::Flags because the operator overload sits in mash
// and not mash::vk 

template<mash::EnumFlag T, mash::EnumFlag E>
constexpr T operator&(T a, E b) {
    return T(mash::to_underlying_wrapper(a) & mash::to_underlying_wrapper(b));
}
    
template<mash::EnumFlag T, mash::EnumFlag E>
constexpr T operator|(T a, E b) {
    return T(mash::to_underlying_wrapper(a) | mash::to_underlying_wrapper(b));
}
