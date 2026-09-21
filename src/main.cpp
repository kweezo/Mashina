#include <print>

#include "core/mashina.hpp"
#include "concurrency/orchestrator.hpp"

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
    mash::Mashina m = mash::Mashina(mashinaInfo);
}