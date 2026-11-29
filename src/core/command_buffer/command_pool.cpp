#include "core/command_buffer/command_pool.hpp"

#include "common/error.hpp"

#include <stdexcept>
#include <utility>
#include <iostream>

namespace mash::vk {

    CommandPool::CommandPool(const CreateInfo& info):
     vkCommandPool(), vkDevice(info.device), flags(info.flags) {
        createCommandPool(info);
    }

    CommandPool::CommandPool(CommandPool&& other) {
        this->vkCommandPool = other.vkCommandPool;
        this->vkDevice = other.vkDevice;
        this->flags = other.flags;

        other.vkCommandPool = VK_NULL_HANDLE;
        other.vkDevice = VK_NULL_HANDLE;
        other.flags = Flags(0);
    }

    void CommandPool::operator=(CommandPool&& other) {
        new (this) CommandPool(std::forward<CommandPool>(other));
    }


    CommandPool::~CommandPool() {
        if (vkCommandPool) {
            std::cout << "ATTENTION COMMAND POOL" << std::hex<< (size_t)vkCommandPool << "HAS BEEN OBLITERATED\n";
            vkDestroyCommandPool(vkDevice, vkCommandPool, nullptr);
        }
    }

    void CommandPool::createCommandPool(const CreateInfo& info) {
        uint32_t queueFamilyIndex = 0;
        switch (info.type) {
            case Type::TRANSFER:
                queueFamilyIndex = info.device.getQeueueFamilyIndex(VK_QUEUE_TRANSFER_BIT);
                break;
            case Type::GRAPHICS:
                queueFamilyIndex = info.device.getQeueueFamilyIndex(VK_QUEUE_GRAPHICS_BIT);
                break;
            default:
                throw std::runtime_error("Invalid queue family type: " + std::to_string(std::to_underlying(info.type)));
        }

        VkCommandPoolCreateInfo poolInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .flags = std::to_underlying(info.flags),
            .queueFamilyIndex = queueFamilyIndex
        };

        MASH_VK_ASSERT(
            vkCreateCommandPool(vkDevice, &poolInfo, nullptr, &vkCommandPool)
        );
    }

    CommandPool::Flags CommandPool::getFlags() const {
        return flags;
    }

    VkDevice CommandPool::getDeviceHandle() const {
        return vkDevice;
    }

    VkCommandPool CommandPool::getCommandPoolHandle() const {
        return vkCommandPool;
    }
;;}