#pragma once

#include "core/device/device.hpp"
#include "common/enum_flags.hpp"

namespace mash::vk {
    class CommandPool {
        friend class CommandBuffer;

        public:
            enum class Type {
                GRAPHICS,
                TRANSFER
            };

            enum class Flags : uint32_t {
                TRANSIENT = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
                SHORT_LIVED = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT
            };

            struct CreateInfo {
                Device& device;

                Type type;
                Flags flags;
            };

            CommandPool() = default;
            CommandPool(const CreateInfo& info);

            CommandPool(CommandPool&) = delete;

            CommandPool(CommandPool&&);
            void operator=(CommandPool&&);

            ~CommandPool();

            Flags getFlags() const;
            VkCommandPool getCommandPoolHandle() const;
        protected:
            VkDevice getDeviceHandle() const; // convenience purposes so we don't need to pass the device to the command buffer
        private:
            void createCommandPool(const CreateInfo& info);

            VkCommandPool vkCommandPool;
            VkDevice vkDevice;

            Flags flags;
    };

    constexpr bool enable_enum_flag(vk::CommandPool::Flags);
}