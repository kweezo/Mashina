#include "memory/allocation/allocation.hpp"

#include <utility>

namespace mash::vk {
    Allocation::Allocation(Allocation&& other) {
        this->vmaAllocation = other.vmaAllocation;
        this->vmaAllocator = other.vmaAllocator;
        this->vmaAllocationInfo = other.vmaAllocationInfo;

        other.vmaAllocation = {};
        other.vmaAllocator = {};
        other.vmaAllocationInfo = {};
    }

    void Allocation::copyDirectlyToAllocation(const std::span<uint8_t> data) {
        if (!(vmaAllocationInfo.memoryType & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
            throw std::runtime_error("Can't upload a buffer directly to an allocation that isn't host visible");
        }

        MASH_VK_ASSERT(
            vmaCopyMemoryToAllocation(vmaAllocator, data.data(), vmaAllocation, 0, data.size())
        );
    }

    bool Allocation::isHostCoherent() {
        return  vmaAllocationInfo.memoryType & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    }

    size_t Allocation::getSize() const {
        return vmaAllocationInfo.size;
    }

    Allocation::Priority Allocation::getPriority() const {
        throw std::runtime_error("UNIMPLEMENTED"); // TODO make macro for ts
    }

    size_t Allocation::getOffset() const {
        return vmaAllocationInfo.offset;
    }
}