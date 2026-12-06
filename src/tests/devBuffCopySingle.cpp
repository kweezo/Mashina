#include <print>
#include <array>

#include "core/mashina.hpp"
#include "concurrency/orchestrator.hpp"
#include "memory/allocator/allocator.hpp"
#include "memory/allocation/allocation_loader.hpp"

#include "common/parse_test_args.hpp"

int main(int argc, char** argv) {
    mash::test::parseArgs(argc, argv);

    mash::Window::CreateInfo windowInfo {
        .width = 800,
        .height = 600,
        .title = "bindow"
    };

    mash::Mashina::CreateInfo mashinaInfo {
        .windowInfo = windowInfo
    };

    mash::Mashina mashina = mash::Mashina(mashinaInfo);

    mash::vk::AllocationLoader::CreateInfo loaderInfo = {
        .instance = mashina.getCore().getInstance(),
        .physicalDevice = mashina.getCore().getPhysicalDevice(),
        .device = mashina.getCore().getDevice()
    };

    mash::vk::AllocationLoader loader = mash::vk::AllocationLoader(loaderInfo);


    // BUFF 1 - SRC CREATION
    std::array<uint8_t, 9> buff1Data = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    mash::vk::Buffer::CreateInfo info = {
        {
            .memType = mash::vk::Allocation::Flags::DEVICE_LOCAL,
            .data = buff1Data,
        },

#ifndef __INTELLISENSE__
        .usageFlags = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT
#endif
    };

    mash::vk::Buffer buff1 = loader.createAllocation(info, nullptr, mash::vk::AllocationLoader::Priority::IMMEDIATE);

    while (loader.isAllocationBusy(buff1)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // BUFF 2 - DST CREATION
    std::array<uint8_t, 9> buff2Data = {0, 0, 0, 0, 0, 0, 0, 0, 0};

    static_assert(buff1Data.size() == buff2Data.size());

    info.memType = mash::vk::Allocation::Flags::HOST_LOCAL | mash::vk::Allocation::Flags::RANDOM_ACCESS;
    info.data = buff2Data;
    mash::vk::Buffer buff2 = loader.createAllocation(info, nullptr, mash::vk::AllocationLoader::Priority::IMMEDIATE);

    loader.bufferToBufferCopy(buff1, buff2, {.srcOffset=0, .dstOffset=0, .size=buff1Data.size()},
         nullptr, mash::vk::AllocationLoader::Priority::IMMEDIATE);

    while (loader.isAllocationBusy(buff2)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    uint8_t* buff2Contents = reinterpret_cast<uint8_t*>(buff2.mapMem());

    for (size_t i = 0; i < buff2Data.size(); i++) {
        if (buff1Data[i] == buff2Contents[i]) {
            continue;
        }

        mash::log_err("Buffer copy failed, mismatch at index {}; expected {} but got {}", i, buff1Data[i], buff2Contents[i]);
        return 1;
    }

    buff2.unmapMem();

    mash::log_info("Buffer copy successful");
}