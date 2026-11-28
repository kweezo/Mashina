#include "memory/allocation/allocation_loader.hpp"

#include <ranges>

#include "core/core.hpp"

namespace mash::vk {

    AllocationLoader::AllocationLoader(const CreateInfo& info): device(&info.device) {
        transferQueues = info.device.getQueueFamilyQueues(VK_QUEUE_TRANSFER_BIT);

        createCommandPool(info);
        createAllocator(info);
    }

    AllocationLoader::~AllocationLoader() {

    }

    void AllocationLoader::updateAllocation(const Allocation& allocation, std::span<uint8_t> data,
        const Semaphore* semaphore, Priority priority) {
        std::set<StagingBuffer>::iterator it = stagingBuffers.upper_bound(allocation.getSize());
        while(it != stagingBuffers.end()) {
            if (it->buffer.getSize() - it->reservedSpace < data.size()) {
                break;
            }
            it++;
        }

        if (it == stagingBuffers.end()) {
            it = addStagingBuff(data);
        }

        VkSemaphore semaphoreHandle = VK_NULL_HANDLE;
        if (semaphore) {
            semaphoreHandle = *semaphore;
        }

        LoadJob job = {
            .allocation = &allocation,
            .region = {
                    .srcOffset = 0,
                    .dstOffset = it->reservedSpace,
                    .size = data.size()
                },
            .srcBuffer = { .stagingBufferHandle = it->getHandle() },
            .userSrcBuffer = false,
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
            .allocation = &dst,
            .region = region,
            .srcBuffer = { .rawHandle = src.getRawHandle().buffer },
            .userSrcBuffer = true,
            .semaphoreHandle = semaphoreHandle
        };

        addJobToQueue(job, priority == Priority::IMMEDIATE);
    }

    void AllocationLoader::addJobToQueue(const LoadJob& job, bool flush) {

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

        return stagingBuffers.emplace(std::move(stagingBuffer)).first;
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

    const AllocationLoader::TransferCommandBuffer& AllocationLoader::getTransferCommandBuffer() {
        std::unique_lock lock(transferCommandBuffersSetMutex);
        std::unique_lock<std::mutex> commandBufferLock = {};

        const TransferCommandBuffer* workingCommandBuffer = nullptr;

        for (const TransferCommandBuffer& commandBuffer : transferCommandBuffers) {
            commandBufferLock = std::unique_lock<std::mutex>(commandBuffer.useMutex, std::try_to_lock);
            if (lock.owns_lock()) {
                workingCommandBuffer = &commandBuffer;
                break;
            }
        }

        if (workingCommandBuffer == nullptr) {
            TransferCmdBufLockPair pair = addTransferCommandBuffer();

            commandBufferLock = std::move(pair.second);
            workingCommandBuffer = &(*pair.first);
        }

        return *workingCommandBuffer;
    }

    void AllocationLoader::processBatchWrapper(void* data) {
        std::shared_ptr<BatchData> batchData((BatchData*)data); // to ensure proper destruction cause we allocate
        // it all nilly willy
        std::bind(&AllocationLoader::processBatch, batchData->allocationLoader, batchData->jobs)();
    }

    void AllocationLoader::processBatch(std::inplace_vector<LoadJob, BATCH_SIZE> jobs) {

        const AllocationLoader::TransferCommandBuffer& commandBuffer = getTransferCommandBuffer();
        commandBuffer.commandBuffer.begin(0);

        std::vector<VkSemaphore> signalSemaphores = {}; // TODO USE INPLACE VECTOR RETARD
        signalSemaphores.reserve(jobs.size());

        for (const LoadJob& job : jobs) {
            if (job.semaphoreHandle != VK_NULL_HANDLE) {
                signalSemaphores.emplace_back(job.semaphoreHandle);
            }

            if(job.allocation->getType() == Allocation::Type::BUFFER) {
                VkBuffer srcHandle = VK_NULL_HANDLE;
                if (job.userSrcBuffer) {
                    srcHandle = job.srcBuffer.rawHandle;
                } else {
                    srcHandle = (*stagingBuffers.find(job.srcBuffer.stagingBufferHandle)).buffer.getRawHandle().buffer;
                }

                vkCmdCopyBuffer(
                    commandBuffer.commandBuffer,
                    srcHandle,
                    job.allocation->getRawHandle().buffer,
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

        commandBuffer.commandBuffer.end();

        VkCommandBuffer commandBufferHandle = commandBuffer.commandBuffer;
        VkQueue queue = transferQueues[nextTransferQueueIndex++ % transferQueues.size()];

        Fence::CreateInfo fenceInfo = {
            .device = *device
        };

        Fence fence = Fence(fenceInfo);
        VkFence fenceHandle = fence;

        VkSubmitInfo submitInfo = {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .waitSemaphoreCount = 0,
            .commandBufferCount = 1,
            .pCommandBuffers = &commandBufferHandle,
            .signalSemaphoreCount = static_cast<uint32_t>(signalSemaphores.size()),
            .pSignalSemaphores = signalSemaphores.data(),
        };

        MASH_VK_ASSERT(
            vkQueueSubmit(queue, 1, &submitInfo, fence)
        );

        MASH_VK_ASSERT(
            vkWaitForFences(*device, 1, &fenceHandle, VK_TRUE, -1)
        );

        vkResetCommandPool(*device, commandPool.getCommandPoolHandle(), 0);
    }

    void AllocationLoader::createCommandPool(const CreateInfo& info) {
        CommandPool::CreateInfo poolInfo = {
            .device = info.device,
            .type = CommandPool::Type::TRANSFER
        };

        commandPool = CommandPool(poolInfo);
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
        CommandBuffer::CreateInfo commandBufferInfo = {
            commandPool,
            CommandBuffer::Level::PRIMARY
        };

        std::lock_guard setLock(transferCommandBuffersSetMutex);
        
        std::set<AllocationLoader::TransferCommandBuffer>::iterator it = 
         transferCommandBuffers.emplace(CommandBuffer(commandBufferInfo)).first;

        return std::make_pair(it, std::unique_lock(it->useMutex));
    }

}