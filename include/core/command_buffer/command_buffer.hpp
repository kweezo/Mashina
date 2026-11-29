#pragma once

#include "core/command_buffer/command_pool.hpp"

namespace mash::vk {
    class CommandBuffer {
        public:
            enum class Level {
                PRIMARY = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                SECONDARY = VK_COMMAND_BUFFER_LEVEL_SECONDARY
            };

            struct CreateInfo {
                const CommandPool& commandPool;

                Level level;
            };

            CommandBuffer() = default;
            CommandBuffer(const CreateInfo& info);
            
            CommandBuffer(const CommandBuffer&) = delete;

            CommandBuffer(CommandBuffer&&);
            void operator=(CommandBuffer&&);

            ~CommandBuffer();

            VkCommandBuffer getRawHandle() const;
            operator VkCommandBuffer() const;

            void begin(VkCommandBufferUsageFlags flags) const;
            void end() const;

            void reset() const;

        private:
            void createCommandBuffer(const CreateInfo& info);

            VkCommandBuffer vkCommandBuffer;
            VkCommandPool vkCommandPool;
            VkDevice vkDevice;

            CommandPool::Flags commandPoolFlags;
    }; 
}