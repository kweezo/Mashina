#include "core/sync/semaphore.hpp"

#include "common/error.hpp"

namespace mash::vk {

    Semaphore::Semaphore(const CreateInfo& info): 
     vkSemaphore(), vkDevice(info.device) {
        createSemaphore(info);
    }

    Semaphore::Semaphore(Semaphore&& other) {
        this->vkDevice = other.vkDevice;
        this->vkSemaphore = other.vkSemaphore;
    }
    
    void Semaphore::operator=(Semaphore&& other) {
        new(this) Semaphore(std::forward<Semaphore>(other));
    }

    Semaphore::~Semaphore() {
        if (vkSemaphore) {
            vkDestroySemaphore(vkDevice, vkSemaphore, nullptr);
        }
    }

    void Semaphore::createSemaphore(const CreateInfo& info) {
        VkSemaphoreCreateInfo semaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
        };

        MASH_VK_ASSERT(
            vkCreateSemaphore(vkDevice, &semaphoreInfo, nullptr, &vkSemaphore)
        );
    }

    VkSemaphore Semaphore::getRawHandle() const {
        return vkSemaphore;
    }

    Semaphore::operator VkSemaphore() const {
        return getRawHandle();
    }
}