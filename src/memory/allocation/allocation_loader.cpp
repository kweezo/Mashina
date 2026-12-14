#include "memory/allocation/allocation_loader.hpp"

#include <ranges>

#include "core/core.hpp"
#include "common/log.hpp"

namespace mash::vk {

    AllocationLoader::AllocationLoader(const CreateInfo& info): device(&info.device) {
        transferQueues = info.device.getQueueFamilyQueues(VK_QUEUE_TRANSFER_BIT);
        commandExecutionThread = std::jthread(std::bind(&AllocationLoader::commandExecutionLoop, this, std::placeholders::_1));

        createAllocator(info);
    }

    AllocationLoader::~AllocationLoader() {
        if (!commandExecutionThread.request_stop()) {
            log_err("Unable to request a stop for command execution thread");
        }
    }

    void AllocationLoader::updateAllocation(const Allocation& allocation, std::span<uint8_t> data,
        const Semaphore* semaphore, Priority priority) {
        std::lock_guard stagingBufferLock(stagingBufferMutex);

        std::set<StagingBuffer>::iterator it = stagingBuffers.upper_bound(allocation.getSize()-1);
        while(it != stagingBuffers.end()) {
            if (static_cast<int64_t>(it->buffer.getSize() - it->reservedSpace) >= static_cast<int64_t>(data.size()) && !it->isBusy) {
                break;
            }
            it++;
        }

        if (it == stagingBuffers.end()) {it->reservedSpace, 
            it = addStagingBuff(data);
        }

        VkSemaphore semaphoreHandle = VK_NULL_HANDLE;
        if (semaphore) {
            semaphoreHandle = *semaphore;
        }

        std::variant<VkBuffer, VkImage> srcHandle{};

        if (allocation.getType() == Allocation::Type::BUFFER) {
            srcHandle = allocation.getRawHandle().buffer;
        } else {
            srcHandle = allocation.getRawHandle().image;
        }

        LoadJob job = {
            .dstHandle = srcHandle,
            .region = {
                    .srcOffset = it->reservedSpace,
                    .dstOffset = 0,
                    .size = data.size()
                },
            .srcBuffer = it->getHandle(),
            .semaphoreHandle = semaphoreHandle
        };

        bool flush = priority == Priority::IMMEDIATE;

        it->reservedSpace += job.region.size;
        addJobToQueue(job, flush);
    }

    void AllocationLoader::bufferToBufferCopy(const Buffer& src, const Buffer& dst, VkBufferCopy region,
         Semaphore* semaphore, Priority priority) {
        VkSemaphore semaphoreHandle = VK_NULL_HANDLE;
        if (semaphore) {
            semaphoreHandle = *semaphore;
        }

        LoadJob job = {
            .dstHandle = dst.getRawHandle().buffer,
            .region = region,
            .srcBuffer = src.getRawHandle().buffer,
            .semaphoreHandle = semaphoreHandle
        };

        addJobToQueue(job, priority == Priority::IMMEDIATE);
    }

    void AllocationLoader::addJobToQueue(const LoadJob& job, bool flush) {

        {
            std::lock_guard loadingListLock(loadingListMutex);
            loadingList.emplace(AllocationLoader::rawHandleVariantToUnion(job.dstHandle));
        }

        if(currentJobQueue.empty()) {
	    	queueWaitTime = std::chrono::system_clock::now();
	    }

        currentJobQueue.emplace_back(job);

	    if (currentJobQueue.size() == BATCH_SIZE || flush) {
            processJobQueue();
	    }
    }

    std::set<AllocationLoader::StagingBuffer>::iterator AllocationLoader::addStagingBuff(std::span<uint8_t> data) {
        Buffer::CreateInfo bufferInfo = {
            {
                .memType = Allocation::Flags::SEQ_WRITE | Allocation::Flags::HOST_LOCAL, // TODO ensure seq_write is enforced
                .data = data
            },
            .usageFlags = VK_BUFFER_USAGE_TRANSFER_SRC_BIT
        };

        StagingBuffer stagingBuffer = {
            .buffer = Buffer(bufferInfo, allocator)
        };

        return stagingBuffers.emplace(std::move(stagingBuffer));
    }

    void AllocationLoader::processJobQueue() {

        BatchData batchData = {
            .allocationLoader = this,
            .jobs = std::inplace_vector<LoadJob, BATCH_SIZE>(currentJobQueue)
        };

        currentJobQueue.clear();

	    Task::CreateInfo taskInfo = {
	        .type = Task::Type::ONESHOT,
	        .name = "bufferCopyBatch-T" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count()),
            .func = std::bind(AllocationLoader::processBatchWrapper, std::placeholders::_1),
            // as much as it pains me to violate RAII I can't think of a clean alternative
            // hopefully mitigated by me immediately tying it to an object in processBatchWrapper
            .userDat = new BatchData(batchData),
	    };

        Task task(taskInfo);

        orchestrator.addTask(task);
    }

    AllocationLoader::TransferCmdBufLockPair AllocationLoader::getTransferCommandBuffer() {
        std::unique_lock transferCommandBuffersSetLock(transferCommandBuffersSetMutex);
        std::unique_lock<std::mutex> commandBufferLock = {};

        for (const TransferCommandBuffer& commandBuffer : transferCommandBuffers) {
            commandBufferLock = std::unique_lock<std::mutex>(commandBuffer.useMutex, std::try_to_lock);
            if (commandBufferLock.owns_lock()) {
                return { &commandBuffer, std::move(commandBufferLock) };
            }
        }

        return addTransferCommandBuffer();
    }

    void AllocationLoader::processBatchWrapper(void* data) {
        std::shared_ptr<BatchData> batchData((BatchData*)data); // to ensure proper destruction cause we allocate
        // it all nilly willy
        std::bind(&AllocationLoader::processBatch, batchData->allocationLoader, batchData->jobs)();
    }

    void AllocationLoader::processBatch(std::inplace_vector<LoadJob, BATCH_SIZE> jobs) {

        TransferCmdBufLockPair transferCmdBufLockPair = getTransferCommandBuffer();
        const AllocationLoader::TransferCommandBuffer& commandBuffer = *transferCmdBufLockPair.first;
        commandBuffer.commandBuffer.begin(0);

        std::inplace_vector<VkSemaphore, BATCH_SIZE> signalSemaphores = {};
        {
            // I'm fine with locking it for this since the recording itself shouldn't take that long
            std::lock_guard stagingBufferLock(stagingBufferMutex);

            for (const LoadJob& job : jobs) {

                if (job.semaphoreHandle != VK_NULL_HANDLE) {
                    signalSemaphores.emplace_back(job.semaphoreHandle);
                }

                if(std::holds_alternative<VkBuffer>(job.dstHandle)) {
                    VkBuffer srcHandle = VK_NULL_HANDLE;
                    if (std::holds_alternative<VkBuffer>(job.srcBuffer)) {
                        srcHandle = std::get<VkBuffer>(job.srcBuffer);
                    } else {
                        const StagingBuffer& stagingBuffer = (*stagingBuffers.find(std::get<StagingBufferHandle>(job.srcBuffer)));
                        srcHandle = stagingBuffer.buffer.getRawHandle().buffer;
                    }

                    vkCmdCopyBuffer(
                        commandBuffer.commandBuffer,
                        srcHandle,
                        std::get<VkBuffer>(job.dstHandle),
                        1,
                        &job.region
                    );

                } else {
                    throw std::runtime_error("UNIMPLEMENTED");
                    //vkCmdCopyBufferToImage(
                    //    commandBuffer.commandBuffer,
                    //    (*stagingBuffers.find(job.stagingBufferHandle)).buffer.vkBuffer,
                    //    job.allocation.getRawHandle().image,

                    //);

                }
            } 
        }
        commandBuffer.commandBuffer.end();

        VkCommandBuffer commandBufferHandle = commandBuffer.commandBuffer;

        Fence::CreateInfo fenceInfo = {
            .device = *device
        };

        Fence fence = Fence(fenceInfo);
        VkFence fenceHandle = fence;

        std::condition_variable fenceSignaledCV = {};

        {
            VkSubmitInfo submitInfo = {
                .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                .waitSemaphoreCount = 0,
                .commandBufferCount = 1,
                .pCommandBuffers = &commandBufferHandle,
                .signalSemaphoreCount = static_cast<uint32_t>(signalSemaphores.size()),
                .pSignalSemaphores = signalSemaphores.data(),
            };

            std::lock_guard submitQueueLock(submitQueueMutex);
            submitQueue.emplace_back(submitInfo, fenceHandle, &fenceSignaledCV);
        }

        commandExecutionCV.notify_one();

        std::mutex fenceSignaledMutex;
        std::unique_lock fenceSignaledLock(fenceSignaledMutex);
        fenceSignaledCV.wait(fenceSignaledLock); // highkey needs to be fixed
        // spurious wakeups and technically maybe the command buffer can finish
        // b4 this hits soo
        // TODO Major

        commandBuffer.commandBuffer.reset();

        {
            std::lock_guard loadingListLock(loadingListMutex);
            for(const LoadJob& job : jobs) {
                loadingList.erase(AllocationLoader::rawHandleVariantToUnion(job.dstHandle));

                if (std::holds_alternative<StagingBufferHandle>(job.srcBuffer)) {
                    const StagingBuffer& stagingBuffer = (*stagingBuffers.find(std::get<StagingBufferHandle>(job.srcBuffer)));
                    stagingBuffer.reservedSpace -= job.region.size;
                    stagingBuffer.isBusy = stagingBuffer.reservedSpace != 0;
                }
            }
        }
    }

    CommandPool AllocationLoader::createCommandPool() {
        CommandPool::CreateInfo poolInfo = {
            .device = *device,
            .type = CommandPool::Type::TRANSFER,
            .flags = CommandPool::Flags::SHORT_LIVED
        };

        return CommandPool(poolInfo);
    }

    void AllocationLoader::createAllocator(const CreateInfo& info) {
        std::vector<std::string_view> enabledExtensions(std::from_range,
             info.instance.getExtensionManager().getSupportedExtensions() 
            | std::views::transform([](std::string& str) { return std::string_view(str); }));

        Allocator::CreateInfo allocatorInfo = {
            .instance = info.instance,
            .device = info.device,
            .physicalDevice = info.physicalDevice,
            .vulkanAPIVersion = Core::VK_API_VERSION,
            .enabledExtensions = enabledExtensions
        };

        allocator = Allocator(allocatorInfo);
    }
    

    AllocationLoader::TransferCmdBufLockPair AllocationLoader::addTransferCommandBuffer() {
        CommandPool commandPool = createCommandPool();

        CommandBuffer::CreateInfo commandBufferInfo = {
            commandPool,
            CommandBuffer::Level::PRIMARY
        };

        std::set<AllocationLoader::TransferCommandBuffer>::iterator it = 
         transferCommandBuffers.emplace(CommandBuffer(commandBufferInfo), std::move(commandPool)).first;

        return std::make_pair(&(*it), std::unique_lock(it->useMutex));
    }

    void AllocationLoader::commandExecutionLoop(std::stop_token stoken) {
        std::mutex commandExecutionMutex;
        std::unique_lock commandExecutionLock(commandExecutionMutex);

        std::vector<std::pair<VkFence, std::condition_variable*>> pendingFenceList = {};

        while (!stoken.stop_requested()) {
            commandExecutionCV.wait_for(commandExecutionLock,
                 std::chrono::milliseconds(COMMAND_EXECUTION_LOOP_WAIT_MS));

            for (auto it = pendingFenceList.begin(); it != pendingFenceList.end(); it++) {
                if (vkWaitForFences(*device, 1, &it->first, true, 0) == VK_TIMEOUT) {
                    continue;
                }

                it->second->notify_one();

                it = pendingFenceList.erase(it);
                if (it == pendingFenceList.end()) {
                    break;
                }
            }

            std::lock_guard submitQueueLock(submitQueueMutex);

            for (SubmitThreadInfo& info : submitQueue) {
                VkQueue queue = transferQueues[nextTransferQueueIndex++ % transferQueues.size()];

                MASH_VK_ASSERT(
                    vkQueueSubmit(queue, 1, &info.submitInfo, info.fenceHandle)
                );

                pendingFenceList.emplace_back(info.fenceHandle, info.fenceSignaledCV);
            }

            submitQueue.clear();
            //cuirrent problem fence is being waited on in another thread, use condition variables
            // to signal when fence is ready
        }
    }

    bool AllocationLoader::isAllocationBusy(const Allocation& allocation) {
        std::lock_guard loadingListLock(loadingListMutex);
        return loadingList.find(allocation.getRawHandle()) != loadingList.end();
    }

    Allocation::RawHandle AllocationLoader::rawHandleVariantToUnion(std::variant<VkBuffer, VkImage> variant) {
        if (std::holds_alternative<VkBuffer>(variant)) {
            return { .buffer = std::get<VkBuffer>(variant) };
        } else {
            return { .image = std::get<VkImage>(variant) };
        }
    }
}