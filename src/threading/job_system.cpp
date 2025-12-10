#include "job_system.h"
#include <iostream>
#include <algorithm>

namespace tyrian::threading {

// Static members
std::unique_ptr<JobSystem> JobSystemManager::s_instance;
std::mutex JobSystemManager::s_mutex;

JobSystem::JobSystem() : JobSystem(std::thread::hardware_concurrency()) {
}

JobSystem::JobSystem(size_t numThreads) {
    if (numThreads == 0) {
        numThreads = std::max(1u, std::thread::hardware_concurrency());
    }
    
    std::cout << "[JobSystem] Initializing with " << numThreads << " worker threads\n";
    m_threads.reserve(numThreads);
}

JobSystem::~JobSystem() {
    stop();
}

void JobSystem::start() {
    if (m_running.load()) {
        return;
    }
    
    m_running = true;
    m_shutdown = false;
    
    // Create worker threads
    for (size_t i = 0; i < m_threads.capacity(); ++i) {
        m_threads.emplace_back(&JobSystem::workerThread, this, i);
    }
    
    std::cout << "[JobSystem] Started " << m_threads.size() << " worker threads\n";
}

void JobSystem::stop() {
    if (!m_running.load()) {
        return;
    }
    
    std::cout << "[JobSystem] Shutting down...\n";
    
    m_shutdown = true;
    m_running = false;
    m_condition.notify_all();
    
    // Wait for all threads to finish
    for (auto& thread : m_threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    
    m_threads.clear();
    std::cout << "[JobSystem] Shutdown complete\n";
}

void JobSystem::waitForCompletion() {
    while (true) {
        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            if (m_jobQueue.empty() && m_activeJobs.load() == 0) {
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void JobSystem::submitJob(Job job) {
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        m_jobQueue.push(std::move(job));
    }
    m_condition.notify_one();
}

size_t JobSystem::getQueuedJobs() const {
    std::lock_guard<std::mutex> lock(m_queueMutex);
    return m_jobQueue.size();
}

void JobSystem::workerThread(size_t threadId) {
    s_threadId = threadId;
    
    while (!m_shutdown.load()) {
        Job job;
        
        {
            std::unique_lock<std::mutex> lock(m_queueMutex);
            m_condition.wait(lock, [this] { return !m_jobQueue.empty() || m_shutdown.load(); });
            
            if (m_shutdown.load()) {
                break;
            }
            
            if (m_jobQueue.empty()) {
                continue;
            }
            
            job = std::move(m_jobQueue.front());
            m_jobQueue.pop();
        }
        
        // Execute job
        m_activeJobs.fetch_add(1);
        
        try {
            job();
        } catch (const std::exception& e) {
            std::cerr << "[JobSystem] Job exception in thread " << threadId 
                      << ": " << e.what() << "\n";
        } catch (...) {
            std::cerr << "[JobSystem] Unknown job exception in thread " << threadId << "\n";
        }
        
        m_activeJobs.fetch_sub(1);
    }
}

// JobSystemManager implementation
JobSystem& JobSystemManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (!s_instance) {
        // Auto-initialize with default thread count
        s_instance = std::make_unique<JobSystem>();
        s_instance->start();
    }
    
    return *s_instance;
}

void JobSystemManager::initialize(size_t numThreads) {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (s_instance) {
        std::cout << "[JobSystem] Already initialized, shutting down previous instance\n";
        s_instance->stop();
        s_instance.reset();
    }
    
    s_instance = std::make_unique<JobSystem>(numThreads);
    s_instance->start();
}

void JobSystemManager::shutdown() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (s_instance) {
        s_instance->stop();
        s_instance.reset();
    }
}

// Convenience functions
void waitForAllJobs() {
    JobSystemManager::getInstance().waitForCompletion();
}

} // namespace tyrian::threading