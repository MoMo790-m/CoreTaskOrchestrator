#pragma once

#include <chrono>

#if !defined(_WIN32)
#include <sys/resource.h>
#include <sys/sysinfo.h>
#endif

namespace radto {

// Lightweight resource monitor used for backpressure and dashboard logging.

class ResourceMonitor {
public:
    struct Usage {
        double cpuPercent{0.0};
        double memPercent{0.0};
    };

    Usage sample() {
        Usage u{};

#if !defined(_WIN32)
        // Memory via sysinfo (Linux/Unix)
        struct sysinfo info;
        if (sysinfo(&info) == 0) {
            double total = static_cast<double>(info.totalram) * info.mem_unit;
            double free = static_cast<double>(info.freeram) * info.mem_unit;
            double used = total - free;
            if (total > 0) {
                u.memPercent = (used / total) * 100.0;
            }
        }

        // CPU approx using getrusage (process CPU time vs wall time)
        struct rusage ru {};
        getrusage(RUSAGE_SELF, &ru);
        double user = ru.ru_utime.tv_sec + ru.ru_utime.tv_usec / 1e6;
        double sys = ru.ru_stime.tv_sec + ru.ru_stime.tv_usec / 1e6;
        double procTime = user + sys;

        auto now = std::chrono::steady_clock::now();
        double wall = std::chrono::duration<double>(now - lastWall_).count();

        if (initialized_) {
            double deltaProc = procTime - lastProcTime_;
            if (wall > 0.0) {
                u.cpuPercent = (deltaProc / wall) * 100.0;
            }
        } else {
            initialized_ = true;
        }

        lastProcTime_ = procTime;
        lastWall_ = now;
#else
        // On Windows we leave values at 0; extend with WinAPI if desired.
#endif

        return u;
    }

private:
    bool initialized_{false};
    double lastProcTime_{0.0};
    std::chrono::steady_clock::time_point lastWall_{std::chrono::steady_clock::now()};
};

} // namespace radto

