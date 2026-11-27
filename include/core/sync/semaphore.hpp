#pragma once

#include "core/device/device.hpp"

namespace mash::vk {
    class Semaphore {
        public:
            struct CreateInfo {
                Device& device;
            };

            Semaphore() = default;
            Semaphore(const CreateInfo& info);

            Semaphore(Semaphore&) = delete;

            Semaphore(Semaphore&&);
            void operator=(Semaphore&&);

            ~Semaphore();

            VkSemaphore getRawHandle() const;
            operator VkSemaphore() const;
        private:

            void createSemaphore(const CreateInfo& info);

            VkSemaphore vkSemaphore;
            VkDevice vkDevice;
    };
}