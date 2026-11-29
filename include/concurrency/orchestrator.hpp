#pragma once

#include "concurrency/task/task.hpp"

#include <unordered_map>
#include <atomic>
#include <vector>
#include <future>
#include <unordered_set>

namespace mash {
    class Orchestrator {
        struct Node {
            Node() = default;
            Node(Node&&); // fuck my fat chud life

            Task task;
            std::unordered_set<std::string> dependees;

            // These 2 are identical
            // but one is meant for sorting purposes
            // and the other for checking if there
            // are any runtime dependencies left
            size_t edgeCount;
            std::atomic_size_t dependenciesLeft;

            std::future<void> returnStatus;

            bool hasRun;
        };

        typedef std::reference_wrapper<Node> RefNode_t;

        public:
            Orchestrator() = default;
            Orchestrator(Orchestrator&) = delete;
            Orchestrator(Orchestrator&&) = delete;

            void start();
            void update();
            void stop();

            void addTask(Task& task);
        private:
            // returns whether all tasks have been finished
            bool updateRunningTasks();

            void orderTasks();

            std::future<void> executePersistentTask(Node& node);
            void executeOneshotTask(Task& task);

            void taskExecutionWrapperPersistent(Node& node);
            void taskExecutionWrapperOneshot(Task task);

            void abortChildren(Node& node); // nothing more to be said here

            void addPendingTasks();

            // This assigns indegrees to all the nodes
            // and sets them up to be sorted
            void resetNodes();

            std::vector<RefNode_t> orderedTasks;

            // Should never be modified when tasks are being run
            // TODO make a lock (how??)
            std::unordered_map<std::string, Node> nodes;

            // Tasks waiting to be added to the nodes map
            // (can only be done in between runs to avoid reallocations)
            std::vector<Node> pendingTasks;

            bool shouldStop;
    };
}