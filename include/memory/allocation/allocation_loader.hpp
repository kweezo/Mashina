#pragma once

#include <set>
#include <array>
#include <unordered_map>
#include <inplace_vector>
#include <mutex>
#include <chrono>
#include <tuple>
#include <condition_variable>
#include <thread>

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

            // when we start substracting copies from reserved space
            // the memory becomes fragmented and we don't know which
            // parts we can safely copy over, so we wait for it to be
            // completely used up (aka busy=false) before we try loading
            // new data onto it
            mutable bool isBusy;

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

        struct SubmitThreadInfo {
            VkSubmitInfo submitInfo;
            VkFence fenceHandle;
            std::condition_variable* fenceSignaledCV;
        };

        struct TransferCommandBuffer {
            CommandPool commandPool; // since command pools are app synchronized we gotta have one per thread
            CommandBuffer commandBuffer;
            // which also means one per cmd buffer in this case
            mutable std::mutex useMutex;

            TransferCommandBuffer() = default;
            TransferCommandBuffer(CommandBuffer&& commandBuffer, CommandPool&& commandPool):
             commandPool(std::move(commandPool)), commandBuffer(std::move(commandBuffer)), useMutex() {}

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
            void bufferToBufferCopy(const Buffer& src, const Buffer& dst,
                 VkBufferCopy region, Semaphore* semaphore, Priority priority);

            bool isAllocationBusy(const Allocation& allocation);

        private:
            typedef std::chrono::time_point<std::chrono::system_clock> time_point_sysclk_t;

            static constexpr size_t COMMAND_EXECUTION_LOOP_WAIT_MS = 5;

            std::set<StagingBuffer>::iterator addStagingBuff(std::span<uint8_t> data);

            void addJobToQueue(const LoadJob& job, bool flush);
    	    void processJobQueue();

            static void processBatchWrapper(void* data);
            void processBatch(std::inplace_vector<LoadJob, BATCH_SIZE> jobs);

            void commandExecutionLoop(std::stop_token stoken);

            // I would LOVE for transfercommandbuffer to be a const reference but mister move semantics said no :(
            typedef std::pair<const TransferCommandBuffer*, std::unique_lock<std::mutex>> TransferCmdBufLockPair;
            TransferCmdBufLockPair addTransferCommandBuffer();
            TransferCmdBufLockPair getTransferCommandBuffer();

            CommandPool createCommandPool();
            void createAllocator(const CreateInfo& info);

            Device* device;
            Orchestrator orchestrator;
            Allocator allocator;

            std::set<StagingBuffer, StagingBufferComparator> stagingBuffers;

            std::mutex transferCommandBuffersSetMutex;
            std::set<TransferCommandBuffer> transferCommandBuffers;

            time_point_sysclk_t queueWaitTime;
            std::inplace_vector<LoadJob, BATCH_SIZE> currentJobQueue;

            std::mutex loadingListMutex;
            std::unordered_set<Allocation::RawHandle> loadingList;

            std::span<VkQueue> transferQueues;
            std::atomic_uint8_t nextTransferQueueIndex;

            std::mutex stagingBufferMutex;

            std::mutex submitQueueMutex;
            std::vector<SubmitThreadInfo> submitQueue;

            std::jthread commandExecutionThread;
            std::condition_variable commandExecutionCV;
    };

    #include "allocation_loader.tpp"
}
