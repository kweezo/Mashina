#include "concurrency/task/task.hpp"

namespace mash{
    Task::Task(CreateInfo& info): createInfo(info) {

    }

    void Task::run() {
        createInfo.func(createInfo.userDat);
    }

    const std::vector<std::string>& Task::getDependencies() const {
        return createInfo.dependencies;
    }

    std::string Task::getName() const {
        return createInfo.name;
    }

    Task::Type Task::getType() const {
        return createInfo.type;
    }
}