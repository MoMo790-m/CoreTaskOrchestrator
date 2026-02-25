#pragma once

#include "Common.hpp"

#include <queue>
#include <unordered_map>
#include <vector>

namespace radto {

// Directed acyclic graph of task dependencies.
// Supports topological sort and cycle detection.

class TaskDAG {
public:
    void addTask(TaskId id) {
        adj_[id];      // ensure key exists
        indegree_[id]; // ensure key exists
    }

    void addDependency(TaskId before, TaskId after) {
        // before -> after (after depends on before)
        adj_[before].push_back(after);
        indegree_[after]++;
    }

    // Returns empty vector if cycle exists.
    std::vector<TaskId> topoSort() const {
        std::unordered_map<TaskId, int> indeg = indegree_;
        std::queue<TaskId> q;
        for (auto& kv : indeg) {
            if (kv.second == 0) q.push(kv.first);
        }
        std::vector<TaskId> order;
        while (!q.empty()) {
            TaskId u = q.front();
            q.pop();
            order.push_back(u);
            auto it = adj_.find(u);
            if (it == adj_.end()) continue;
            for (TaskId v : it->second) {
                if (--indeg[v] == 0) q.push(v);
            }
        }
        if (order.size() != adj_.size()) {
            return {}; // cycle detected
        }
        return order;
    }

    bool hasCycle() const {
        return topoSort().empty() && !adj_.empty();
    }

private:
    std::unordered_map<TaskId, std::vector<TaskId>> adj_;
    std::unordered_map<TaskId, int> indegree_;
};

} // namespace radto

