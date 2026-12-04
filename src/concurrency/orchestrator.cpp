#include "concurrency/orchestrator.hpp"

#include "common/log.hpp"

namespace mash {

    void Orchestrator::start() {
        shouldStop = false;

        addPendingTasks();
        orderTasks();
        std::ignore = updateRunningTasks();
    }

    void Orchestrator::update() {
        bool allTasksFinished = updateRunningTasks();

        if (allTasksFinished && !shouldStop) {
            start();
        }
    }

    void Orchestrator::stop() {
        shouldStop = true;
    }

    // Kahn's algo thingy to sort tasks
    void Orchestrator::orderTasks() {
        std::vector<RefNode_t> taskQueue = {};

        resetNodes();

        for (auto& [name, node] : nodes) {
            if (node.task.getDependencies().size() == 0) { // no dependees, means it's one of the starting nodes
                taskQueue.emplace_back(node);
            }
        }

        // cigany recursion
        while (!taskQueue.empty()) {
            Node& currentNode = taskQueue.back();
            taskQueue.pop_back();

            orderedTasks.emplace_back(currentNode); 

            for (const std::string& dependeeName : currentNode.dependees) {
                Node& dependee = nodes[dependeeName];

                dependee.edgeCount--;

                if (dependee.edgeCount == 0) {
                    taskQueue.emplace_back(dependee);
                }
            }
        }
    }

    void Orchestrator::abortChildren(Node& task) {
        std::vector<RefNode_t> taskQueue = {task};

        // a lot of code is duplicated here but afaik there isn't a nice
        // way to reuse it
        while (!taskQueue.empty()) {
            Node& currentNode = taskQueue.back();
            currentNode.hasRun = true;
            taskQueue.pop_back();

            for (const std::string& dependeeName : currentNode.dependees) {
                taskQueue.push_back(nodes[dependeeName]);
            }
        }
    }

    void Orchestrator::resetNodes() {
        for (auto& [name, node] : nodes) {
                node.edgeCount = node.task.getDependencies().size();
                node.dependenciesLeft = node.task.getDependencies().size();
                node.hasRun = false;
                node.returnStatus = std::future<void>(); // make sure to invalidate the future
            for (const std::string& name : node.task.getDependencies()) {
                try {
                    Node& depNode = nodes.at(name);

                    depNode.dependees.insert(node.task.getName());
                } catch (std::out_of_range& e) {
                    throw std::runtime_error("Task named " + name + " is depended on but it is missing");
                }
            } 
        }
    }

    bool Orchestrator::updateRunningTasks() {
        bool allTasksFinished = true;

        for(Node& node : orderedTasks) {
            if (node.hasRun) {
                continue;
            }

            allTasksFinished = false;

            // the future will only be valid when the task has/is being run
            // therefore we can use it to make sure we don't run it multiple times
            if (node.dependenciesLeft == 0 && !node.returnStatus.valid()) {
                node.returnStatus = executePersistentTask(node);
                continue;
            }

            if (!node.returnStatus.valid()) {
                continue;
            }

            std::future_status status = node.returnStatus.wait_for(
                std::chrono::seconds(0)
            ); // return instantly and see if its valifd

            // also handles deferred futures
            if (status == std::future_status::timeout) {
                continue;
            }

            // we set hasRun here as it also serves as sort of a flag
            // as to whether we've also processed the finished task
            node.hasRun = true;

            try {
                node.returnStatus.get();
            } catch (std::exception& e) {
                abortChildren(node);
                log_err("A task named: {} threw an exception, aborting all dependees\n\t Exception message: {}", node.task.getName(), e.what());
            }
        }

        return allTasksFinished;
    }

    std::future<void> Orchestrator::executePersistentTask(Node& node) {
        return std::async(
            &Orchestrator::taskExecutionWrapperPersistent, this, std::reference_wrapper(node));
    }

    void Orchestrator::executeOneshotTask(Task& task) {
        std::thread(std::bind(&Orchestrator::taskExecutionWrapperOneshot, this, task)).detach();
    }
    
    void Orchestrator::taskExecutionWrapperPersistent(Node& node) {
        try {
            node.task.run(); 
        } catch (std::exception& e) {
            throw e;
        }

        for (const std::string& dependeeName : node.dependees) {
            nodes[dependeeName].dependenciesLeft--;
        }
    }

    void Orchestrator::taskExecutionWrapperOneshot(Task task) {
        std::println("NEW THREAD STARTED");
        try {
            task.run(); 
        } catch (std::runtime_error& e) {
            std::println("CRASH CRASH CRASH {}", e.what());
            //TODO error jandling for oneshot tasks
            throw e;
        }
    }

    void Orchestrator::addTask(Task& task) {
        if (task.getType() == Task::Type::PERSISTENT) {
            Node node = {};
            node.task = task;

            pendingTasks.emplace_back(std::move(node));
        } else {
            // I hate that I have to do this, but futures returned by std::asyinc can't be destructed till they
            // are done, meaning I would have to store and manage their state
            executeOneshotTask(task);
        }
    }

    void Orchestrator::addPendingTasks() {
        for (Node& task : pendingTasks) {
            nodes.emplace(task.task.getName(), std::move(task));
        }

        pendingTasks.clear();
    }

    Orchestrator::Node::Node(Node&& other) {
        this->task = std::move(other.task);
        this->dependees = std::move(other.dependees);
        this->returnStatus = std::move(other.returnStatus);
        this->edgeCount = other.edgeCount;
        this->hasRun = other.hasRun;
        
        new(&this->dependenciesLeft) std::atomic_size_t(other.dependenciesLeft.load()); // gayest thing i've had to do today
    }
}