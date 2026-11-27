#pragma once

#include "core/device/device.hpp"

namespace mash::vk {
    class Fence {
        public:
            struct CreateInfo {
                Device& device;
            };

            Fence() = default;
            Fence(const CreateInfo& info);

            Fence(Fence&) = delete;

            Fence(Fence&&);
            void operator=(Fence&&);

            ~Fence();

            VkFence getRawHandle() const;
            operator VkFence() const;
        private:

            void createFence(const CreateInfo& info);

            VkFence vkFence;
            VkDevice vkDevice;
    };
}