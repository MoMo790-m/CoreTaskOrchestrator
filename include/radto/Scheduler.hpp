#pragma once

#include "Common.hpp"
#include "LoadBalancer.hpp"
#include "Observer.hpp"
#include "ResourceMonitor.hpp"
#include "SchedulingStrategy.hpp"
#include "TaskDAG.hpp"
#include "WorkerNode.hpp"

#include <atomic>
#include <condition_variable>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace radto {

// Scheduler singleton orchestrates task ingestion, dependency management,
// scheduling strategy, and worker dispatching, and exposes a dashboard.

class Scheduler : public ITaskObserver {
public:
    static Scheduler& instance() {
        static Scheduler instance;
        return instance;
    }

    Scheduler(const Scheduler&) = delete;
    Scheduler& operator=(const Scheduler&) = delete;

    void setStrategy(std::unique_ptr<SchedulingStrategy> strategy) {
        std::lock_guard<std::mutex> lock(mtx_);
        strategy_ = std::move(strategy);
    }

    void initWorkers(int count) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (!workers_.empty()) return;
        for (int i = 0; i < count; ++i) {
            workers_.push_back(std::make_shared<WorkerNode>(i, this));
        }
        lb_ = std::make_unique<LoadBalancer>(workers_);
    }

    void submitTask(const TaskPtr& task) {
        std::lock_guard<std::mutex> lock(mtx_);
        tasks_[task->getId()] = task;
        statuses_[task->getId()] = TaskStatus::PENDING;
        dag_.addTask(task->getId());
        // Tasks are pushed into the scheduling strategy once dispatchLoop starts.
    }

    void addDependency(TaskId before, TaskId after) {
        std::lock_guard<std::mutex> lock(mtx_);
        dag_.addTask(before);
        dag_.addTask(after);
        dag_.addDependency(before, after);
        if (dag_.hasCycle()) {
            throw std::runtime_error("Cycle detected in task dependency graph");
        }
    }

    void start() {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            if (started_) return;
            started_ = true;
        }
        dispatchThread_ = std::thread(&Scheduler::dispatchLoop, this);
        dashboardThread_ = std::thread(&Scheduler::dashboardLoop, this);
    }

    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            stop_ = true;
        }
        cvReady_.notify_all();
        if (dispatchThread_.joinable()) dispatchThread_.join();
        if (dashboardThread_.joinable()) dashboardThread_.join();
    }

    // Observer callbacks from WorkerNode
    void onTaskCompleted(TaskId id) override {
        std::lock_guard<std::mutex> lock(mtx_);
        statuses_[id] = TaskStatus::COMPLETED;
        completedCount_++;
    }

    void onTaskFailed(TaskId id, const std::string& reason) override {
        std::lock_guard<std::mutex> lock(mtx_);
        statuses_[id] = TaskStatus::FAILED;
        completedCount_++;
        std::cerr << "[" << nowString() << "] Task " << id
                  << " failed: " << reason << "\n";
    }

    std::size_t completedCount() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return completedCount_;
    }

private:
    Scheduler()
        : strategy_(std::make_unique<PrioritySchedulingStrategy>()) {}

    mutable std::mutex mtx_;
    std::condition_variable cvReady_;
    std::unique_ptr<SchedulingStrategy> strategy_;
    std::unordered_map<TaskId, TaskPtr> tasks_;
    std::unordered_map<TaskId, TaskStatus> statuses_;
    TaskDAG dag_;
    std::vector<std::shared_ptr<WorkerNode>> workers_;
    std::unique_ptr<LoadBalancer> lb_;
    std::thread dispatchThread_;
    std::thread dashboardThread_;
    bool started_{false};
    std::atomic<bool> stop_{false};
    std::size_t completedCount_{0};
    ResourceMonitor resourceMonitorDispatch_;
    ResourceMonitor resourceMonitorDashboard_;

    void dispatchLoop() {
        // Build topological order once at start
        std::vector<TaskId> order;
        {
            std::lock_guard<std::mutex> lock(mtx_);
            order = dag_.topoSort();
            if (order.empty() && !tasks_.empty()) {
                std::cerr << "Deadlock/cycle in dependencies, cannot schedule.\n";
                return;
            }
            for (TaskId id : order) {
                auto it = tasks_.find(id);
                if (it != tasks_.end()) {
                    strategy_->addTask(it->second);
                    statuses_[id] = TaskStatus::READY;
                }
            }
        }

        while (!stop_) {
            TaskPtr nextTask;
            {
                std::unique_lock<std::mutex> lock(mtx_);
                cvReady_.wait(lock, [&] {
                    return stop_ || !strategy_->empty();
                });
                if (stop_) break;

                auto usage = resourceMonitorDispatch_.sample();
                if (usage.cpuPercent > 90.0 || usage.memPercent > 90.0) {
                    // Backpressure: resources too high, wait briefly and retry.
                    std::cout << "[" << nowString()
                              << "] Backpressure: CPU=" << usage.cpuPercent
                              << "% MEM=" << usage.memPercent << "%\n";
                    lock.unlock();
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    continue;
                }

                if (!strategy_->empty()) {
                    nextTask = strategy_->getNextTask();
                    if (nextTask) {
                        statuses_[nextTask->getId()] = TaskStatus::RUNNING;
                    }
                }
            }

            if (nextTask) {
                WorkerNode* worker = lb_ ? lb_->chooseWorker() : nullptr;
                if (worker) {
                    worker->assignTask(nextTask);
                }
            }
        }
    }

    void dashboardLoop() {
        using namespace std::chrono_literals;
        while (!stop_) {
            {
                std::lock_guard<std::mutex> lock(mtx_);
                auto usage = resourceMonitorDashboard_.sample();
                std::size_t pending = 0;
                std::size_t running = 0;
                std::size_t done = 0;
                for (auto& kv : statuses_) {
                    switch (kv.second) {
                        case TaskStatus::PENDING:
                        case TaskStatus::READY:
                            pending++;
                            break;
                        case TaskStatus::RUNNING:
                            running++;
                            break;
                        case TaskStatus::COMPLETED:
                        case TaskStatus::FAILED:
                            done++;
                            break;
                    }
                }
                std::cout << "[" << nowString() << "] "
                          << "PENDING=" << pending
                          << " RUNNING=" << running
                          << " DONE=" << done
                          << " CPU~" << usage.cpuPercent << "%"
                          << " MEM~" << usage.memPercent << "%\n";
            }
            std::this_thread::sleep_for(500ms);
        }
    }
};

} // namespace radto

