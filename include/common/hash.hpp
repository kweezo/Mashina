#pragma once

#include <type_traits>

template<class T>
requires (std::is_integral_v<T>)
// it's a function cause the hashing may be subject to change if I find it necessary
inline T combineHashes(T a, T b) {
    return a ^ b;
}