#pragma once

#include "config.hpp"
#include "graph.hpp"
#include "process_manager.hpp"

#include <cstddef>
#include <deque>
#include <map>
#include <semaphore.h>
#include <string>

class Scheduler {
public:
    Scheduler(const Config& config, int max_jobs);
    ~Scheduler();

    Scheduler(const Scheduler&) = delete;
    Scheduler& operator=(const Scheduler&) = delete;

    bool run();

private:
    bool try_acquire(const Job& job);
    void release(const Job& job);
    void destroy_semaphores() noexcept;

    bool start_ready_job();
    void complete_job(int id);

    Graph graph_;
    ProcessManager processes_;

    int max_jobs_;
    std::map<std::string, sem_t> semaphores_;

    std::map<int, std::size_t> remaining_dependencies_;
    std::deque<int> ready_jobs_;
};
