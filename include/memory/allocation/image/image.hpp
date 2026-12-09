#pragma once

#include "memory/allocation/allocation.hpp"

namespace mash::vk {
    class Image : Allocation {
        public:
            struct CreateInfo : public Allocation::CreateInfo<Image> {
                VkFormat format;
                VkExtent2D extent;
                VkImageUsageFlags usage;
            };

            Image() = default;

            Image(Image&) = delete;
            Image(Image&&);

            ~Image();

            virtual Type getType() const override;
            virtual RawHandle getRawHandle() const override;
        private:
            Image(const CreateInfo& info, const Allocator& allocator);

            void createImage(const CreateInfo& info, const Allocator& allocator);

            VkImage vkImage;
    
    };
}