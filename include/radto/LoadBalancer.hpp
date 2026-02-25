#pragma once

#include "WorkerNode.hpp"

#include <limits>
#include <memory>
#include <vector>

namespace radto {

// Simple least-connections load balancer across worker nodes.

class LoadBalancer {
public:
    explicit LoadBalancer(std::vector<std::shared_ptr<WorkerNode>> workers)
        : workers_(std::move(workers)) {}

    WorkerNode* chooseWorker() {
        WorkerNode* best = nullptr;
        int bestActive = std::numeric_limits<int>::max();
        for (auto& w : workers_) {
            int active = w->getActiveTasks();
            if (active < bestActive) {
                bestActive = active;
                best = w.get();
            }
        }
        return best;
    }

private:
    std::vector<std::shared_ptr<WorkerNode>> workers_;
};

} // namespace radto

