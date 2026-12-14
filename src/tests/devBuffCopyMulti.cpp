#include <print>
#include <array>

#include "core/mashina.hpp"
#include "concurrency/orchestrator.hpp"
#include "memory/allocator/allocator.hpp"
#include "memory/allocation/allocation_loader.hpp"

#include "common/parse_test_args.hpp"

template<size_t N>
void waitForBuffers(std::array<mash::vk::Buffer, N>& buffers, mash::vk::AllocationLoader& loader) {
    // this might be the most questionable code flow
    // I hav ever written
    while (true) {
        restart:
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        for(const mash::vk::Buffer& buffer : buffers) {
            if (loader.isAllocationBusy(buffer)) {
                goto restart;
            }
        }
        break;
    }
}

int main(int argc, char** argv) {
    constexpr size_t BUFFER_LENGTH = 100;
    constexpr size_t BUFFER_COUNT = 100;
    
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


    // BUFFER SRC CREATION
    std::array<uint8_t, BUFFER_LENGTH> srcBuffData = 
    [&]() consteval {
        std::array<uint8_t, BUFFER_LENGTH> arr = {};
        for (uint32_t i = 0; i < arr.size(); i++) {
            arr[i] = i;
        }

        return arr;
    }();

    mash::vk::Buffer::CreateInfo info = {
        {
            .memType = mash::vk::Allocation::Flags::DEVICE_LOCAL,
            .data = srcBuffData,
        },

#ifndef __INTELLISENSE__
        .usageFlags = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT
#endif
    };

    std::array<mash::vk::Buffer, BUFFER_COUNT> srcBuffers{};

    for (mash::vk::Buffer& buffer : srcBuffers) {
        buffer = loader.createAllocation(info, 0, mash::vk::AllocationLoader::Priority::NORMAL);
    }

    waitForBuffers(srcBuffers, loader);


    // BUFFER DST CREATION
    std::array<uint8_t, BUFFER_LENGTH> dstBuffData = {};
    std::array<mash::vk::Buffer, BUFFER_COUNT> dstBuffers{};

    info.data = dstBuffData;
    info.memType = mash::vk::Allocation::Flags::HOST_LOCAL | mash::vk::Allocation::Flags::RANDOM_ACCESS;

    for (size_t i = 0; i < srcBuffers.size(); i++) {
        dstBuffers[i] = loader.createAllocation(info, 0, mash::vk::AllocationLoader::Priority::NORMAL);
        loader.bufferToBufferCopy(srcBuffers[i], dstBuffers[i], {.srcOffset=0, .dstOffset=0, .size=BUFFER_LENGTH}, nullptr, mash::vk::AllocationLoader::Priority::NORMAL);
    }

    waitForBuffers(dstBuffers, loader);

    for (size_t i = 0; i < BUFFER_COUNT; i++) {
        uint8_t* data = reinterpret_cast<uint8_t*>(dstBuffers[i].mapMem());

        // I dont use memcmp since I want the index of the differing byte
        for (size_t y = 0; y < BUFFER_LENGTH; y++) {
            if (data[y] == srcBuffData[y]) { continue; }

            mash::log_err("Buffer copy failed, mismatch at index {}; expected {} but got {}", y, srcBuffData[y], data[y]);
            return 1;
        }

        dstBuffers[i].unmapMem();
    }

    mash::log_info("All buffer copies passed successfully");
}