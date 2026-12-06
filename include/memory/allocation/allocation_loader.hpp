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
#include <variant>

#include "concurrency/orchestrator.hpp"
#include "memory/allocation/buffer/buffer.hpp"
#include "core/command_buffer/command_pool.hpp"
#include "core/command_buffer/command_buffer.hpp"
#include "core/sync/semaphore.hpp"
#include "core/sync/fence.hpp"

namespace mash::vk {
    // This file is full of random stuff with different terminologies invented by me
    // that need to do a lot of different things so I'm going to try my best documnt everything
    // so its at least half comprehensible
    class AllocationLoader {
        // the amount of jobs to be processed at once
        static constexpr size_t BATCH_SIZE = 4;

        typedef size_t StagingBufferHandle;

        // Info for a given job - aka info on how to upload data to allocation
        struct LoadJob {
            std::variant<VkBuffer, VkImage> dstHandle;

            VkBufferCopy region;
            
            // This is needed as we can either use the staging buffer
            // we manage here or a user provided one, and different
            // behaviour is needed for both
            std::variant<
                StagingBufferHandle,
                VkBuffer
            > srcBuffer;

            VkSemaphore semaphoreHandle;
        };

        // All the info we could need regarding a given staging buffer
        struct StagingBuffer {
            Buffer buffer;
            // All the load jobs that use it
            mutable std::inplace_vector<LoadJob, BATCH_SIZE> loadJobs;
            // all the space on it that's been reserved on it,
            // the reserved blocks are tightly packed from the start
            // so the next free one is always going to be at
            // buffPtr + reservedSpace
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

        struct StagingBufferComparator {
            // transparent comparators basically allow us to define
            // custom comparisons between different types
            // aka StagingBuffer < size_t
            // and not just conventional size_t < size_t or whatever           
            using is_transparent = std::true_type;
            
            bool operator()(const StagingBuffer& a, const StagingBuffer& b) const {
                return a.buffer.getSize() < b.buffer.getSize();
            }

            bool operator()(const StagingBuffer& a, const size_t b) const {
                return a.buffer.getSize() < b;
            }

            bool operator()(const size_t a, const StagingBuffer& b) const {
                return a < b.buffer.getSize();
            }
        };

        // The data needed for a given batch executed on a new thread
        // basically just its jobs and "this"
        struct BatchData {
            AllocationLoader* allocationLoader;
            std::inplace_vector<LoadJob, BATCH_SIZE> jobs;
        };

        // Since all the submissions for a given queue need to be done in one thread
        // we have a whole new thread just for submitting the command buffers
        // the recording thread A will give the submission thread B this struct and thread B
        // will handle it
        struct SubmitThreadInfo {
            VkSubmitInfo submitInfo;
            VkFence fenceHandle;
            // since fences also need to be waited on in the same thread the command buffer
            // was submitted in we signal to thread A when the fence is finished with this cv 
            std::condition_variable* fenceSignaledCV;
        };

        // honestly the most comprehensible struct here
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

            // ALL allocations have to be created through here
            template<class T>
            T::parent createAllocation(const T& info, const Semaphore* semaphore, Priority priority);

            void updateAllocation(const Allocation& allocation, std::span<uint8_t> data,
                const Semaphore* semaphore, Priority priority);
            void bufferToBufferCopy(const Buffer& src, const Buffer& dst,
                 VkBufferCopy region, Semaphore* semaphore, Priority priority);

            // does an std::unordered_set lookup so be mindful of performance
            bool isAllocationBusy(const Allocation& allocation);

        private:
            typedef std::chrono::time_point<std::chrono::system_clock> time_point_sysclk_t;

            // how often the thread submitting the command buffers will run its loop
            // basically timeout in cv.wait_for, we have a timeout so it also iterates and checks
            // through the fences
            static constexpr size_t COMMAND_EXECUTION_LOOP_WAIT_MS = 5;

            std::set<StagingBuffer>::iterator addStagingBuff(std::span<uint8_t> data);

            void addJobToQueue(const LoadJob& job, bool flush);
    	    void processJobQueue();

            // a wrapper function so processBatch can be called as a member method with "this"
            // and so we can unpack the void* pointer
            static void processBatchWrapper(void* data);
            void processBatch(std::inplace_vector<LoadJob, BATCH_SIZE> jobs);

            void commandExecutionLoop(std::stop_token stoken);

            // I would LOVE for transfercommandbuffer to be a const reference but mister move semantics said no :(
            typedef std::pair<const TransferCommandBuffer*, std::unique_lock<std::mutex>> TransferCmdBufLockPair;
            TransferCmdBufLockPair addTransferCommandBuffer();
            TransferCmdBufLockPair getTransferCommandBuffer();

            CommandPool createCommandPool();
            void createAllocator(const CreateInfo& info);

            // this is the glue that holds Allocation::RawHandle and std::variant together and I hate it
            static Allocation::RawHandle rawHandleVariantToUnion(std::variant<VkBuffer, VkImage> variant);

            Device* device;
            Orchestrator orchestrator;
            Allocator allocator;

            // since std::set insertion can reshuffle the elements
            // i need to lock it down when recording command buffers
            // in different threads
            std::mutex stagingBufferMutex;
            std::multiset<StagingBuffer, StagingBufferComparator> stagingBuffers;

            std::mutex transferCommandBuffersSetMutex;
            std::set<TransferCommandBuffer> transferCommandBuffers;

            time_point_sysclk_t queueWaitTime;
            std::inplace_vector<LoadJob, BATCH_SIZE> currentJobQueue;

            // The list of all the allocations we are currently using
            // Keeping track so we can tell the user whether theyre busy
            std::mutex loadingListMutex;
            std::unordered_set<Allocation::RawHandle> loadingList;

            std::span<VkQueue> transferQueues;
            std::atomic_uint8_t nextTransferQueueIndex;

            // submit queues given to a separate thread so all the submissions can
            // happen in one thread
            std::mutex submitQueueMutex;
            std::vector<SubmitThreadInfo> submitQueue;

            // the thread where all the submissions will happen along with a cv
            // so it can be signaled when a new submission is available
            std::jthread commandExecutionThread;
            std::condition_variable commandExecutionCV;
    };

    #include "allocation_loader.tpp"
}
