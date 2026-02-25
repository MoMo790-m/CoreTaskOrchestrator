#pragma once

#include <chrono>
#include <ctime>
#include <string>

namespace radto {

inline std::string nowString() {
    using namespace std::chrono;
    auto t = system_clock::to_time_t(system_clock::now());
    char buf[32];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
    return std::string(buf);
}

enum class TaskType { CPU_BOUND, IO_BOUND, NETWORK_BOUND };
enum class TaskStatus { PENDING, READY, RUNNING, COMPLETED, FAILED };

using TaskId = int;

} // namespace radto

