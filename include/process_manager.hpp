#pragma once

#include "job.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <signal.h>
#include <sys/types.h>
#include <utility>

class ProcessManager {
public:
    ProcessManager();
    ~ProcessManager();

    ProcessManager(const ProcessManager&) = delete;
    ProcessManager& operator=(const ProcessManager&) = delete;

    void start(const Job& job);
    std::optional<std::pair<int, bool>> poll();
    void wait_any();
    void terminate_all() noexcept;

    std::size_t count() const;

private:
    sigset_t signals_;
    sigset_t previous_mask_;

    std::map<pid_t, int> job_by_pid_;
};
