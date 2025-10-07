// Bachelor of Software Engineering
// Media Design School
// Auckland
// New Zealand
//
// (c) Media Design School
//
// File Name : CThreadPool.cpp
// Description : class that handles all tasks into threads. uses unique locks to make sure no race conditions happen. Able to return textures loaded in the threads.
// Author : Daniel West
// Mail : daniel.west@mds.ac.nz

#include "CThreadPool.h"

// defines m_stop and m_taskCount
CThreadPool::CThreadPool(int num_threads) : m_stop(false), m_taskCount(0)
{
    // Create worker threads
    for (auto i = 0; i < num_threads; i++) 
    {
        // add threads to a thread vector with lambda
        m_workers.emplace_back([this] 
            {
                // Worker thread loop
                while (true) 
                {
                    std::function<sf::Texture()> task;
                    // braces so lock unlocks after tasks is popped
                    {
                        std::unique_lock<std::mutex> lock(m_queueMutex);
                        // loop reiterates until there is a task in the queue or the pool is being stopped
                        m_condition.wait(lock, [this] { return m_stop || !m_tasks.empty(); });
                        // if the pool is being stopped and there are no more tasks then exit the loop
                        if (m_stop && m_tasks.empty()) return;
                        // Move the task from the queue
                        task = std::move(m_tasks.front());
                        m_tasks.pop();
                    }
                    // Execute the task and store the result
                    sf::Texture result = task();
                    // safely access m_TaskCount with a lock guard
                    std::lock_guard<std::mutex> lock(m_queueMutex);
                    // lower task count so we can check if all tasks are completed later
                    m_taskCount--;
                    std::lock_guard<std::mutex> result_lock(m_resultMutex);
                    m_results.push_back(result);
                    m_condition.notify_all();
                }
            }
        );
    }
}

CThreadPool::~CThreadPool()
{
    // braces so lock unlocks after stop = true
    {
        std::unique_lock<std::mutex> lock(m_queueMutex);
        // Set the stop flag to true to stop worker threads
        m_stop = true;
    }
    // Notify all threads that the pool is being stopped
    m_condition.notify_all();
    // Join all worker threads
    for (std::thread& worker : m_workers)
    {
        worker.join();
    }
}

std::vector<sf::Texture> CThreadPool::getResults()
{
    // lock until all tasks are complete
    std::unique_lock<std::mutex> lock(m_queueMutex);
    // Wait until task count is zero with lambda
    m_condition.wait(lock, [this] { return m_taskCount == 0; });
    return m_results;
}

sf::Texture CThreadPool::getResult()
{
    // watch the result queue
    std::unique_lock<std::mutex> lock(m_resultMutex);
    // Wait until not empty
    m_condition.wait(lock, [this] { return !m_results.empty(); });
    sf::Texture result = m_results.front();
    m_results.erase(m_results.begin());
    return result;
}
