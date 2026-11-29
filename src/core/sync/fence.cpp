#include "core/sync/fence.hpp"

#include "common/error.hpp"

namespace mash::vk {

    Fence::Fence(const CreateInfo& info): 
     vkFence(), vkDevice(info.device) {
        createFence(info);
    }

    Fence::Fence(Fence&& other) {
        this->vkDevice = other.vkDevice;
        this->vkFence = other.vkFence;
    }
    
    void Fence::operator=(Fence&& other) {
        new(this) Fence(std::forward<Fence>(other));
    }

    Fence::~Fence() {
        if (vkFence) {
            vkDestroyFence(vkDevice, vkFence, nullptr);
        }
    }

    void Fence::createFence(const CreateInfo& info) {
        VkFenceCreateInfo semaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO
        };

        MASH_VK_ASSERT(
            vkCreateFence(vkDevice, &semaphoreInfo, nullptr, &vkFence)
        );
    }

    VkFence Fence::getRawHandle() const {
        return vkFence;
    }

    Fence::operator VkFence() const {
        return getRawHandle();
    }
}