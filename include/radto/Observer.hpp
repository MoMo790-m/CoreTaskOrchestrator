#pragma once

#include "Common.hpp"

#include <string>

namespace radto {

// Observer for task lifecycle events (completion/failure).

class ITaskObserver {
public:
    virtual ~ITaskObserver() = default;
    virtual void onTaskCompleted(TaskId id) = 0;
    virtual void onTaskFailed(TaskId id, const std::string& reason) = 0;
};

} // namespace radto

