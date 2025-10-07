// Bachelor of Software Engineering
// Media Design School
// Auckland
// New Zealand
//
// (c) Media Design School
//
// File Name : CThreadPool.h
// Description : class that handles all tasks into threads. uses unique locks to make sure no race conditions happen. Able to return textures loaded in the threads.
// Author : Daniel West
// Mail : daniel.west@mds.ac.nz

//#include "CTask.h"
#include <SFML/Graphics.hpp>
#include "CDownloader.h"
#include <iostream>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>

class CThreadPool {
public:
    // constructor creates the thread pool with the specified number of threads 
    CThreadPool(int num_threads);

    // destructor stops the pool and waits for all threads to finish
    ~CThreadPool();

    // template needs to be in header file
    // alias used to pass lambda into queue
    template<class T>
    void Queue(T&& t) 
    {
        // braces so lock unlocks after incrementing tasks
        {
            std::unique_lock<std::mutex> lock(m_queueMutex);
            // Add the task to the queue
            m_tasks.emplace(std::forward<T>(t));
            m_taskCount++;  // count tasks remaining to complete
        }
       
        // Notify one waiting thread that a new task is available
        m_condition.notify_one();
    }

    // get the results of all executed tasks
    std::vector<sf::Texture> getResults();

    // get one result from executed tasks
    sf::Texture getResult();

private:
    // Vector to store worker threads
    std::vector<std::thread> m_workers;
    // Queue to store tasks that return a texture
    std::queue<std::function<sf::Texture()>> m_tasks;
    // Mutex for synchronizing access to the task queue
    std::mutex m_queueMutex;
    // Mutex for synchronizing access to the results vector
    std::mutex m_resultMutex;
    // Condition variable for signaling when a new task is available or the pool is being stopped
    std::condition_variable m_condition;
    // atomic bool indicating whether the pool is being stopped
    std::atomic_bool m_stop;
    // How many tasks are currently processing
    size_t m_taskCount;
    // Vector to store results of executed tasks
    std::vector<sf::Texture> m_results;
};

