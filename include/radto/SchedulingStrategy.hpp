#pragma once

#include "MinHeap.hpp"
#include "Task.hpp"

#include <memory>
#include <queue>

namespace radto {

using TaskPtr = std::shared_ptr<BaseTask>;

// Strategy interface for pluggable scheduling algorithms.

class SchedulingStrategy {
public:
    virtual ~SchedulingStrategy() = default;
    virtual void addTask(const TaskPtr& task) = 0;
    virtual TaskPtr getNextTask() = 0;
    virtual bool empty() const = 0;
};

// Priority-based scheduling using a custom MinHeap.

class PrioritySchedulingStrategy : public SchedulingStrategy {
public:
    PrioritySchedulingStrategy()
        : heap_(HeapCompare{}) {}

    void addTask(const TaskPtr& task) override {
        heap_.push(task);
    }

    TaskPtr getNextTask() override {
        if (heap_.empty()) return nullptr;
        TaskPtr t = heap_.top();
        heap_.pop();
        return t;
    }

    bool empty() const override { return heap_.empty(); }

private:
    struct HeapCompare {
        bool operator()(const TaskPtr& a, const TaskPtr& b) const {
            // Lower numeric value = higher priority
            return a->getPriority() < b->getPriority();
        }
    };

    MinHeap<TaskPtr, HeapCompare> heap_;
};

// Simple FIFO Round-Robin scheduling.

class RoundRobinSchedulingStrategy : public SchedulingStrategy {
public:
    void addTask(const TaskPtr& task) override {
        q_.push(task);
    }

    TaskPtr getNextTask() override {
        if (q_.empty()) return nullptr;
        TaskPtr t = q_.front();
        q_.pop();
        return t;
    }

    bool empty() const override { return q_.empty(); }

private:
    std::queue<TaskPtr> q_;
};

} // namespace radto

