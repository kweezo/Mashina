#include "core/command_buffer/command_buffer.hpp"

#include "common/error.hpp"

#include <print>
#include <utility>

namespace mash::vk {
    CommandBuffer::CommandBuffer(const CreateInfo& info):
     vkCommandPool(info.commandPool.getCommandPoolHandle()), vkDevice(info.commandPool.getDeviceHandle()), commandPoolFlags(info.commandPool.getFlags()) {
        createCommandBuffer(info);
    }
            
    CommandBuffer::CommandBuffer(CommandBuffer&& other) {
        this->vkCommandBuffer = other.vkCommandBuffer;
        this->vkDevice = other.vkDevice;
        this->vkCommandPool = other.vkCommandPool;
        this->commandPoolFlags = other.commandPoolFlags;

        other.vkCommandBuffer = VK_NULL_HANDLE;
        other.vkDevice = VK_NULL_HANDLE;
        other.vkCommandPool = VK_NULL_HANDLE;
        other.commandPoolFlags = CommandPool::Flags(0);
    }

    void CommandBuffer::operator=(CommandBuffer&& other) {
        new(this) CommandBuffer(std::forward<CommandBuffer>(other));
    }

    CommandBuffer::~CommandBuffer() {
        if (vkCommandBuffer) {
            vkFreeCommandBuffers(vkDevice, vkCommandPool, 1, &vkCommandBuffer);
        }
    }

    VkCommandBuffer CommandBuffer::getRawHandle() const {
        return vkCommandBuffer;
    }

    CommandBuffer::operator VkCommandBuffer() const {
        return vkCommandBuffer;
    }

    void CommandBuffer::createCommandBuffer(const CreateInfo& info) {
        VkCommandBufferAllocateInfo allocInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = vkCommandPool,
            .level = static_cast<VkCommandBufferLevel>(std::to_underlying(info.level)),
            .commandBufferCount = 1
        };

        MASH_VK_ASSERT(
            vkAllocateCommandBuffers(vkDevice, &allocInfo, &vkCommandBuffer)
        );
    }
    
    void CommandBuffer::begin(VkCommandBufferUsageFlags flags) const {
        VkCommandBufferBeginInfo beginInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = flags,
        };

        MASH_VK_ASSERT(
            vkBeginCommandBuffer(vkCommandBuffer, &beginInfo)
        );
    }
    
    void CommandBuffer::end() const{
        MASH_VK_ASSERT(
            vkEndCommandBuffer(vkCommandBuffer)
        );
    }


    void CommandBuffer::reset() const {
        std::println("COMMAND POOL FLAGS {}", std::to_underlying(commandPoolFlags));
        if ((commandPoolFlags & CommandPool::Flags::SHORT_LIVED) != CommandPool::Flags::SHORT_LIVED) {
            throw std::runtime_error("Tried to reset a command buffer whose command pool doesn't allow it");
        }

        MASH_VK_ASSERT(
            vkResetCommandBuffer(vkCommandBuffer, 0)
        );
    }
}