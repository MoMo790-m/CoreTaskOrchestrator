#include "radto/radto.hpp"

int main() {
    using namespace radto;

    Scheduler& sched = Scheduler::instance();

    // Swap scheduling algorithms at runtime (Strategy Pattern)
    // Priority-based by default:
    sched.setStrategy(std::make_unique<PrioritySchedulingStrategy>());
    // To test Round Robin instead, comment the above and uncomment:
    // sched.setStrategy(std::make_unique<RoundRobinSchedulingStrategy>());

    // Initialize worker thread pool (Orchestrator managing WorkerNodes)
    unsigned int hw = std::thread::hardware_concurrency();
    if (hw == 0) hw = 4;
    sched.initWorkers(static_cast<int>(hw));

    // Build stress test with 10,000+ tasks
    const int N = 10000;
    for (int i = 0; i < N; ++i) {
        int priority = i % 100; // simple varying priority
        std::shared_ptr<BaseTask> task;

        if (i % 3 == 0) {
            task = std::make_shared<CpuBoundTask>(i, priority, 4000);
        } else if (i % 3 == 1) {
            task = std::make_shared<IoBoundTask>(i, priority, 5);
        } else {
            task = std::make_shared<NetworkBoundTask>(i, priority, 5);
        }

        sched.submitTask(task);

        // Simple chain dependency every 100 tasks
        if (i > 0 && i % 100 == 0) {
            try {
                sched.addDependency(i - 1, i); // i depends on i-1
            } catch (const std::exception& ex) {
                std::cerr << "Dependency error: " << ex.what() << "\n";
            }
        }
    }

    // Start orchestrator (Scheduler + dashboard)
    sched.start();

    // Wait until most tasks complete or timeout
    using namespace std::chrono_literals;
    auto start = std::chrono::steady_clock::now();
    while (true) {
        std::size_t done = sched.completedCount();
        if (done >= static_cast<std::size_t>(N)) {
            break;
        }
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - start);
        if (elapsed.count() > 60) {
            std::cerr << "Timeout waiting for tasks to finish. Completed: "
                      << done << " / " << N << "\n";
            break;
        }
        std::this_thread::sleep_for(500ms);
    }

    std::cout << "Final completed tasks: " << sched.completedCount() << "\n";

    sched.shutdown();
    return 0;
}

