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

    void AllocationLoader::updateAllocation(const Allocation& allocation, std::span<uint8_t> data, const Semaphore* semaphore) {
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

        LoadJob job = {
            .allocation = &allocation,
            .size = data.size(),
            .stagingBufferSrcOffset = it->reservedSpace,
            .stagingBufferHandle = it->getHandle(),
            .semaphoreHandle = *semaphore
        };

        addJobToQueue(*it, job);
    }

    void AllocationLoader::addJobToQueue(const StagingBuffer& stagingBuffer, const LoadJob& job) {
        stagingBuffer.reservedSpace += job.size;

        if(currentJobQueue.empty()) {
	    	queueWaitTime = std::chrono::system_clock::now();
	    }

        currentJobQueue.emplace_back(job);

	    if (currentJobQueue.size() == BATCH_SIZE) {
        
	    }
    }

    std::set<AllocationLoader::StagingBuffer>::iterator AllocationLoader::addStagingBuff(std::span<uint8_t> data) {
        Buffer::CreateInfo bufferInfo = {
            {
                .priority = Allocation::Priority::IMMEDIATE,
                .memType = Allocation::Flags::HOST_VISIBLE,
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

	    Task::CreateInfo taskInfo = {
	        .type = Task::Type::PERSISTENT,
	        .name = "bufferCopyBatch-T" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count())
	    };

    }

    void AllocationLoader::processBatchWrapper(void* data) {
        BatchData batchData = *reinterpret_cast<BatchData*>(data);

        std::bind(&AllocationLoader::processBatch, batchData.allocationLoader, batchData.jobs)();

    }

    const AllocationLoader::TransferCommandBuffer& AllocationLoader::getTransferCommandBuffer() {
        std::unique_lock lock(transferCommandBuffersSetMutex);

        const TransferCommandBuffer* workingCommandBuffer = nullptr;

        for (const TransferCommandBuffer& commandBuffer : transferCommandBuffers) {
            if (commandBuffer.useMutex.try_lock()) {
                workingCommandBuffer = &commandBuffer;
                break;
            }

        }

        if (workingCommandBuffer == nullptr) {
            TransferCmdBufLockPair pair = addTransferCommandBuffer();

            lock = std::move(pair.second);
            workingCommandBuffer = &(*pair.first);
        }

        return *workingCommandBuffer;
    }

    void AllocationLoader::processBatch(std::array<LoadJob, BATCH_SIZE> jobs) {

        const AllocationLoader::TransferCommandBuffer& commandBuffer = getTransferCommandBuffer();
        commandBuffer.commandBuffer.begin(0);

        std::vector<VkSemaphore> signalSemaphores = {};
        signalSemaphores.reserve(jobs.size());

        for (const LoadJob& job : jobs) {
            if (job.semaphoreHandle != VK_NULL_HANDLE) {
                signalSemaphores.emplace_back(job.semaphoreHandle);
            }

            if(job.allocation->getType() == Allocation::Type::BUFFER) {
                VkBufferCopy region = {
                    .srcOffset = job.stagingBufferSrcOffset,
                    .dstOffset = job.allocation->getOffset(),
                    .size = job.size
                };

                vkCmdCopyBuffer(
                    commandBuffer.commandBuffer,
                    (*stagingBuffers.find(job.stagingBufferHandle)).buffer.vkBuffer,
                    job.allocation->getRawHandle().buffer,
                    1,
                    &region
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
        VkQueue queue = transferQueues[nextTransferQueueIndex++];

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
        
        std::set<AllocationLoader::TransferCommandBuffer>::iterator it = {};
         transferCommandBuffers.emplace(CommandBuffer(commandBufferInfo)).first;
        
        return std::make_pair(it, std::unique_lock(it->useMutex));
    }

}