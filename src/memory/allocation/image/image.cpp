#include "memory/allocation/image/image.hpp"

namespace mash::vk {
    Image::Image(const CreateInfo& info, const Allocator& allocator) {
        createImage(info, allocator);
    }

    void Image::createImage(const CreateInfo& info, const Allocator& allocator) {
        VmaAllocationCreateInfo allocationInfo = getAllocationCreateInfo(info);

        VkImageCreateInfo imageInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = info.format,
            .extent = {info.extent.width, info.extent.height, 1},
            .mipLevels = 1, // TODO
            .arrayLayers = 1,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = info.usage,
            .sharingMode = (info.queueFamilyIndices.size() <= 1) ?
             VK_SHARING_MODE_EXCLUSIVE : VK_SHARING_MODE_CONCURRENT,
            .queueFamilyIndexCount = static_cast<uint32_t>(info.queueFamilyIndices.size()),
            .pQueueFamilyIndices = info.queueFamilyIndices.data(),
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
        };

        MASH_VK_ASSERT(
            vmaCreateImage(allocator.getAllocator(), &imageInfo, &allocationInfo, &vkImage, &vmaAllocation, &vmaAllocationInfo)
        );
    }
    
    Allocation::Type Image::getType() const {
        return Allocation::Type::IMAGE;
    }
    
    Allocation::RawHandle Image::getRawHandle() const {
        return {.image = vkImage};
    }
}