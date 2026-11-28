#pragma once

#include <span>

#include "core/device/device.hpp"
#include "memory/allocation/allocation.hpp"

namespace mash::vk {
    class Buffer : public Allocation {
        friend class AllocationLoader;

        public:
            // sort by size, we'll look for an empty buffer of adequate size,
            // if none are present create one that's big enough, only delete them
            // as needed, this way we'll always have a good readyness to allocate
            struct CreateInfo : public Allocation::CreateInfo<Buffer> {
                VkBufferUsageFlags usageFlags;
            };

            Buffer() = default;

            Buffer(Buffer&) = delete;
            Buffer(Buffer&&);

            void operator=(Buffer&&);

            ~Buffer();

            virtual Type getType() const override;
            virtual RawHandle getRawHandle() const override;
        protected:
            Buffer(const CreateInfo& info, const Allocator& allocator);

        private:
            void createBuffer(const CreateInfo& info, const Allocator& allocator);

            VkBuffer vkBuffer;

            //atomic bool isBusy
#ifndef __INTELLISENSE__
//            #error TODO
#endif
    };
}