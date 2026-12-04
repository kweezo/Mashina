#include <print>

#include "core/mashina.hpp"
#include "concurrency/orchestrator.hpp"
#include "memory/allocator/allocator.hpp"
#include "memory/allocation/allocation_loader.hpp"

void func(void* str) {
    std::println("Task 1 {}", (const char*)str);
}

void func1(void*) {
    std::println("Task 2");
}

int main() {
    mash::Window::CreateInfo windowInfo {
        .width = 800,
        .height = 600,
        .title = "bindow"
    };

    mash::Mashina::CreateInfo mashinaInfo {
        .windowInfo = windowInfo
    };

    mash::Orchestrator orc = mash::Orchestrator();
    mash::Task::CreateInfo taskInfo {
        .type = mash::Task::Type::PERSISTENT,
        .name = "name",
        .func = func,
        .userDat = (void*)"hello",
        .dependencies = { "existent_task" },
    };

    mash::Task::CreateInfo taskInfo1 {
        .type = mash::Task::Type::PERSISTENT,
        .name = "existent_task",
        .func = func1,
    };

    for (std::string_view str : mash::vk::Allocator::getPreferredExtensions()) {
        std::println("{}", str);
    }
    mash::Mashina m = mash::Mashina(mashinaInfo);

    mash::vk::AllocationLoader::CreateInfo loaderInfo = {
        .instance = m.getCore().getInstance(),
        .physicalDevice = m.getCore().getPhysicalDevice(),
        .device = m.getCore().getDevice()
    };

    mash::vk::AllocationLoader loader = mash::vk::AllocationLoader(loaderInfo);

    std::vector<uint8_t> data = {1, 2, 3, 4};
    std::vector<uint8_t> data1 = {0, 0, 0, 0};

    mash::vk::Buffer::CreateInfo info = {
        {
            .memType = mash::vk::Allocation::Flags::DEVICE_LOCAL,
            .data = data,
        },

#ifndef __INTELLISENSE__
        .usageFlags = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT
#endif
    };

    mash::vk::Buffer buff1 = loader.createAllocation(info, nullptr, mash::vk::AllocationLoader::Priority::IMMEDIATE);

    while (loader.isAllocationBusy(buff1)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    info.memType = mash::vk::Allocation::Flags::HOST_LOCAL | mash::vk::Allocation::Flags::RANDOM_ACCESS;
    info.data = data1;
    mash::vk::Buffer buff2 = loader.createAllocation(info, nullptr, mash::vk::AllocationLoader::Priority::IMMEDIATE);

    loader.bufferToBufferCopy(buff1, buff2, {.srcOffset=0, .dstOffset=0, .size=4},
         nullptr, mash::vk::AllocationLoader::Priority::IMMEDIATE);

    while (loader.isAllocationBusy(buff2)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    uint8_t* chars = reinterpret_cast<uint8_t*>(buff2.mapMem());
    std::println("{} {} {} {}", (int)chars[0], (int)chars[1], (int)chars[2], (int)chars[3]);
    buff2.unmapMem();
    /*
    mash::Task task = mash::Task(taskInfo);
    mash::Task task1 = mash::Task(taskInfo1);

    orc.addTask(task);
    orc.addTask(task1);
    orc.start();

    for (int i = 0; i < 10000; i++) {
        orc.update();
    }

    orc.stop();

    std::this_thread::sleep_for(std::chrono::seconds(1));
    */
    
}