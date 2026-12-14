#pragma once

#include <random>

namespace mash {
    typedef __uint128_t UUID_t;

    namespace __uuid {

        // this is waaay overengineered but I like it that way
        // compile time recursion :D
        template <size_t N>
        inline UUID_t generatePart() {
            static std::random_device rd{};

            if constexpr (N == 1) {
                return rd();
            } else {
                return generatePart<N-1>() +
                 (static_cast<UUID_t>(rd()) >> (N*sizeof(std::random_device::result_type)*8));
            }
        }
    }

    inline UUID_t generateUUID() {
        // for now i pray it returns a 32 bit number
        return __uuid::generatePart<sizeof(UUID_t)/sizeof(std::random_device::result_type)-1>();
    }
}
