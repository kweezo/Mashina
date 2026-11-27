#include "memory/allocation/buffer/buffer.hpp"

#include "common/error.h"

#include <exception>
#include <cstring>

namespace mash::vk {
   Buffer::Buffer(const CreateInfo& info, const Allocator& allocator): Allocation(info) {
        createBuffer(info, allocator);

        if (info.memType & Flags::HOST_VISIBLE) {
            copyDirectlyToAllocation(info.data);
        }
    }

    Buffer::Buffer(Buffer&& other): Allocation(std::move(other)) {
        this->vkBuffer = other.vkBuffer;

        other.vkBuffer = VK_NULL_HANDLE;
    }

    void Buffer::operator=(Buffer&& other) {
        new(this) Buffer(std::forward<Buffer>(other));
    }
    
    Buffer::~Buffer() {
        if (vkBuffer) {
            vmaDestroyBuffer(vmaAllocator, vkBuffer, vmaAllocation);
        }
    }

    void Buffer::createBuffer(const CreateInfo& info, const Allocator& allocator) {
        if (info.data.empty()) [[unlikely]] {
            throw std::runtime_error("Data size must be non zero on buffer creation");
        }

        if (info.usageFlags == 0) [[unlikely]] {
            throw std::runtime_error("Buffer usage flags must not be zero");
        }

        VkBufferCreateInfo bufferInfo {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = info.data.size(),
            .usage = info.usageFlags,
            .sharingMode = (info.queueFamilyIndices.size() <= 1) ?
             VK_SHARING_MODE_EXCLUSIVE : VK_SHARING_MODE_CONCURRENT,
            .queueFamilyIndexCount = static_cast<uint32_t>(info.queueFamilyIndices.size()),
            .pQueueFamilyIndices = info.queueFamilyIndices.data()
        };

        VmaAllocationCreateInfo allocationCreateInfo = getAllocationCreateInfo(info);

        MASH_VK_ASSERT(
            vmaCreateBuffer(
                allocator.getAllocator(),
                &bufferInfo,
                &allocationCreateInfo,
                &vkBuffer,
                &vmaAllocation,
                &vmaAllocationInfo
            )
        );
    }

    Allocation::Type Buffer::getType() const {
        return Type::BUFFER;
    }

    Allocation::RawHandle Buffer::getRawHandle() const {
        return {vkBuffer};
    }


}