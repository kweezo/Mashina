#pragma once

#include <set>
#include <array>
#include <unordered_map>
#include <inplace_vector>
#include <mutex>
#include <chrono>
#include <tuple>

#include "concurrency/orchestrator.hpp"
#include "memory/allocation/buffer/buffer.hpp"
#include "core/command_buffer/command_pool.hpp"
#include "core/command_buffer/command_buffer.hpp"
#include "core/sync/semaphore.hpp"
#include "core/sync/fence.hpp"

namespace mash::vk {
    class AllocationLoader {
        static constexpr size_t BATCH_SIZE = 4;

        typedef size_t StagingBufferHandle;

        struct LoadJob {
            const Allocation* allocation;

            VkBufferCopy region;
            
            union {
                StagingBufferHandle stagingBufferHandle;
                VkBuffer rawHandle;
            } srcBuffer;
            bool userSrcBuffer;

            VkSemaphore semaphoreHandle;
        };

        struct StagingBuffer {
            Buffer buffer;
            mutable std::inplace_vector<LoadJob, BATCH_SIZE> loadJobs;
            mutable size_t reservedSpace;

            inline StagingBufferHandle getHandle() const {
                return buffer.getSize();
            }

            bool operator<(const StagingBuffer& other) {
                return buffer.getSize() < other.buffer.getSize();
            }
        };

        struct StagingBufferComparator
        {
            using is_transparent = std::true_type;
            
            bool operator()(const StagingBuffer& a, const StagingBuffer& b) const {
                return a.buffer.getSize() < b.buffer.getSize();
            }

            bool operator()(const StagingBuffer& a, const size_t b) const {
                return a.buffer.getSize() < b;
            }

            bool operator()(const size_t a, const StagingBuffer& b) const { return a < b.buffer.getSize(); }
        };

        struct BatchData {
            AllocationLoader* allocationLoader;
            std::inplace_vector<LoadJob, BATCH_SIZE> jobs;
        };

        struct TransferCommandBuffer {
            CommandBuffer commandBuffer;
            mutable std::mutex useMutex;

            TransferCommandBuffer() = default;
            TransferCommandBuffer(CommandBuffer&& commandBuffer): commandBuffer(std::move(commandBuffer)), useMutex() {}

            bool operator<(const TransferCommandBuffer& other) const {
                return commandBuffer.getRawHandle() < other.commandBuffer.getRawHandle();
            }
        };

        public:
            /* The options respresent:
            * IMMEDIATE: Make the buffer available ASAP
            * NORMAL: Wait a bit for other buffers so they can be batched together (1 frame?)
            * LAZY: lazy, but immediately loaded on request without batching
            * Note that if the buffer is host visible this doesn't do anything
            */
            enum class Priority {
                IMMEDIATE,
                NORMAL,
                LAZY
            };



            struct CreateInfo {
                Instance& instance;
                PhysicalDevice& physicalDevice;
                Device& device;
            };

            AllocationLoader() = default;
            AllocationLoader(const CreateInfo& info);

            AllocationLoader(Allocation&) = delete;
            AllocationLoader(Allocation&&) = delete;

            ~AllocationLoader();

            template<class T>
            T::parent createAllocation(const T& info, const Semaphore* semaphore, Priority priority);

            void updateAllocation(const Allocation& allocation, std::span<uint8_t> data,
                const Semaphore* semaphore, Priority priority);
            bool isAllocationReady(const Allocation& allocation) const;
            void bufferToBufferCopy(const Buffer& src, const Buffer& dst,
                 VkBufferCopy region, Semaphore* semaphore, Priority priority);

        private:
            typedef std::chrono::time_point<std::chrono::system_clock> time_point_sysclk_t;

            std::set<StagingBuffer>::iterator addStagingBuff(std::span<uint8_t> data);

            void addJobToQueue(const LoadJob& job, bool flush);
    	    void processJobQueue();

            static void processBatchWrapper(void* data);
            void processBatch(std::inplace_vector<LoadJob, BATCH_SIZE> jobs);

            typedef std::pair<std::set<TransferCommandBuffer>::iterator, std::unique_lock<std::mutex>> TransferCmdBufLockPair;
            TransferCmdBufLockPair addTransferCommandBuffer();
            const TransferCommandBuffer& getTransferCommandBuffer();

            void createCommandPool(const CreateInfo& info);
            void createAllocator(const CreateInfo& info);

            Device* device;
            Orchestrator orchestrator;
            Allocator allocator;
            CommandPool commandPool;

            std::set<StagingBuffer, StagingBufferComparator> stagingBuffers;

            std::recursive_mutex transferCommandBuffersSetMutex;
            std::set<TransferCommandBuffer> transferCommandBuffers;

            time_point_sysclk_t queueWaitTime;
            std::inplace_vector<LoadJob, BATCH_SIZE> currentJobQueue;

            std::mutex loadingFinishedMutex;
            std::unordered_map<Allocation::RawHandle, bool> loadingFinished;

            std::span<VkQueue> transferQueues;
            std::atomic_uint8_t nextTransferQueueIndex;
    };

    #include "allocation_loader.tpp"
}
