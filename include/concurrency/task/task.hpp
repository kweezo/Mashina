#pragma once

#include <functional>
#include <string>

namespace mash {
    class Task {
        public:
            enum class Type {
                ONESHOT,
                PERSISTENT
            };

            struct CreateInfo {
                Type type;
                std::string name;

                std::function<void(void*)> func;
                void* userDat;

                std::vector<std::string> dependencies;
            };

            Task() = default;
            Task(CreateInfo& info);

            const std::vector<std::string>& getDependencies() const; 
            std::string getName() const;
            Task::Type getType() const;

            void run();

        private:
            CreateInfo createInfo;
    };
}