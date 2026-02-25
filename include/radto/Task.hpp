#pragma once

#include "Common.hpp"

#include <cmath>
#include <chrono>
#include <thread>

namespace radto {

class BaseTask {
public:
    BaseTask(TaskId id, int priority, TaskType type)
        : id_(id), priority_(priority), type_(type) {}

    virtual ~BaseTask() = default;

    TaskId getId() const { return id_; }
    int getPriority() const { return priority_; }
    void setPriority(int p) { priority_ = p; }
    TaskType getType() const { return type_; }

    virtual void execute() = 0;

protected:
    TaskId id_;
    int priority_;
    TaskType type_;
};

class CpuBoundTask : public BaseTask {
public:
    CpuBoundTask(TaskId id, int priority, int workIterations)
        : BaseTask(id, priority, TaskType::CPU_BOUND),
          workIterations_(workIterations) {}

    void execute() override {
        volatile double x = 0;
        for (int i = 0; i < workIterations_; ++i) {
            x += std::sin(static_cast<double>(i)) *
                 std::cos(static_cast<double>(i));
        }
        (void)x;
    }

private:
    int workIterations_;
};

class IoBoundTask : public BaseTask {
public:
    IoBoundTask(TaskId id, int priority, int millis)
        : BaseTask(id, priority, TaskType::IO_BOUND),
          sleepMs_(millis) {}

    void execute() override {
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs_));
    }

private:
    int sleepMs_;
};

class NetworkBoundTask : public BaseTask {
public:
    NetworkBoundTask(TaskId id, int priority, int millis)
        : BaseTask(id, priority, TaskType::NETWORK_BOUND),
          simulatedLatencyMs_(millis) {}

    void execute() override {
        std::this_thread::sleep_for(std::chrono::milliseconds(simulatedLatencyMs_));
    }

private:
    int simulatedLatencyMs_;
};

} // namespace radto

