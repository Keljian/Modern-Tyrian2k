#pragma once

#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <functional>
#include <future>
#include <memory>
#include <type_traits>

namespace tyrian::threading {

class JobSystem {
public:
    using Job = std::function<void()>;
    
    JobSystem();
    explicit JobSystem(size_t numThreads);
    ~JobSystem();
    
    // Non-copyable, movable
    JobSystem(const JobSystem&) = delete;
    JobSystem& operator=(const JobSystem&) = delete;
    JobSystem(JobSystem&&) = default;
    JobSystem& operator=(JobSystem&&) = default;
    
    // Start/stop the job system
    void start();
    void stop();
    void waitForCompletion();
    
    // Job submission
    template<typename F, typename... Args>
    auto submit(F&& f, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>>;
    
    void submitJob(Job job);
    
    // Parallel for loop
    template<typename IndexType, typename Func>
    void parallelFor(IndexType start, IndexType end, Func&& func);
    
    // Status
    [[nodiscard]] bool isRunning() const { return m_running; }
    [[nodiscard]] size_t getThreadCount() const { return m_threads.size(); }
    [[nodiscard]] size_t getQueuedJobs() const;
    [[nodiscard]] size_t getActiveJobs() const { return m_activeJobs.load(); }

private:
    void workerThread(size_t threadId);
    
    std::vector<std::thread> m_threads;
    std::queue<Job> m_jobQueue;
    mutable std::mutex m_queueMutex;
    std::condition_variable m_condition;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_shutdown{false};
    std::atomic<size_t> m_activeJobs{0};
    
    // Thread-local storage for worker ID
    inline static thread_local size_t s_threadId = 0;
};

// Template implementations
template<typename F, typename... Args>
auto JobSystem::submit(F&& f, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>> {
    using ReturnType = std::invoke_result_t<F, Args...>;
    
    auto task = std::make_shared<std::packaged_task<ReturnType()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );
    
    std::future<ReturnType> result = task->get_future();
    
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        m_jobQueue.emplace([task]() { (*task)(); });
    }
    
    m_condition.notify_one();
    return result;
}

template<typename IndexType, typename Func>
void JobSystem::parallelFor(IndexType start, IndexType end, Func&& func) {
    const size_t totalJobs = static_cast<size_t>(end - start);
    const size_t threadCount = m_threads.size();
    
    if (totalJobs <= 1 || threadCount <= 1) {
        // Single-threaded execution
        for (IndexType i = start; i < end; ++i) {
            func(i);
        }
        return;
    }
    
    // Calculate jobs per thread
    const size_t jobsPerThread = totalJobs / threadCount;
    const size_t remainder = totalJobs % threadCount;
    
    std::vector<std::future<void>> futures;
    futures.reserve(threadCount);
    
    IndexType currentStart = start;
    
    for (size_t i = 0; i < threadCount && currentStart < end; ++i) {
        IndexType threadEnd = currentStart + static_cast<IndexType>(jobsPerThread);
        
        // Distribute remainder to early threads
        if (i < remainder) {
            threadEnd += 1;
        }
        
        // Clamp to end
        threadEnd = std::min(threadEnd, end);
        
        futures.emplace_back(submit([=, &func]() {
            for (IndexType j = currentStart; j < threadEnd; ++j) {
                func(j);
            }
        }));
        
        currentStart = threadEnd;
    }
    
    // Wait for all jobs to complete
    for (auto& future : futures) {
        future.wait();
    }
}

// Singleton access
class JobSystemManager {
public:
    static JobSystem& getInstance();
    static void initialize(size_t numThreads = 0);
    static void shutdown();
    
private:
    static std::unique_ptr<JobSystem> s_instance;
    static std::mutex s_mutex;
};

// Convenience functions
template<typename F, typename... Args>
auto submitJob(F&& f, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>> {
    return JobSystemManager::getInstance().submit(std::forward<F>(f), std::forward<Args>(args)...);
}

template<typename IndexType, typename Func>
void parallelFor(IndexType start, IndexType end, Func&& func) {
    JobSystemManager::getInstance().parallelFor(start, end, std::forward<Func>(func));
}

void waitForAllJobs();

} // namespace tyrian::threading