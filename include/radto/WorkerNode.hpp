#pragma once

#include "Common.hpp"
#include "Observer.hpp"
#include "ResourceMonitor.hpp"
#include "Task.hpp"

#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>

namespace radto {

// WorkerNode represents a single worker thread executing tasks.
// It encapsulates its own queue and telemetry.

class WorkerNode {
public:
    WorkerNode(int id, ITaskObserver* observer)
        : id_(id), observer_(observer) {
        workerThread_ = std::thread(&WorkerNode::run, this);
    }

    ~WorkerNode() {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            stop_ = true;
        }
        cv_.notify_all();
        if (workerThread_.joinable()) {
            workerThread_.join();
        }
    }

    int getId() const { return id_; }

    void assignTask(const std::shared_ptr<BaseTask>& task) {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            queue_.push(task);
            activeTasks_++;
        }
        cv_.notify_one();
    }

    // Encapsulated telemetry
    int getActiveTasks() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return activeTasks_;
    }

    double getCpuUsage() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return cpuUsage_;
    }

    double getMemUsage() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return memUsage_;
    }

private:
    int id_;
    ITaskObserver* observer_{nullptr};
    mutable std::mutex mtx_;
    std::condition_variable cv_;
    std::queue<std::shared_ptr<BaseTask>> queue_;
    std::thread workerThread_;
    bool stop_{false};
    int activeTasks_{0};
    double cpuUsage_{0.0};
    double memUsage_{0.0};

    void run() {
        ResourceMonitor monitor;
        while (true) {
            std::shared_ptr<BaseTask> task;
            {
                std::unique_lock<std::mutex> lock(mtx_);
                cv_.wait(lock, [&] { return stop_ || !queue_.empty(); });
                if (stop_ && queue_.empty()) {
                    break;
                }
                task = queue_.front();
                queue_.pop();
            }

            try {
                task->execute();
                if (observer_) {
                    observer_->onTaskCompleted(task->getId());
                }
            } catch (const std::exception& ex) {
                if (observer_) {
                    observer_->onTaskFailed(task->getId(), ex.what());
                }
            }

            auto usage = monitor.sample();
            {
                std::lock_guard<std::mutex> lock(mtx_);
                activeTasks_--;
                cpuUsage_ = usage.cpuPercent;
                memUsage_ = usage.memPercent;
            }
        }
    }
};

} // namespace radto

