#include "scheduler.hpp"

#include <cerrno>
#include <iostream>
#include <stdexcept>
#include <system_error>

Scheduler::Scheduler(const Config& config, int max_jobs)
    : graph_(config.get_jobs()), max_jobs_(max_jobs) {
    if (max_jobs <= 0) {
        throw std::invalid_argument("Invalid job limit");
    }

    if (graph_.has_cycle()) {
        throw std::runtime_error("Cycle in graph");
    }

    if (!graph_.has_start_and_finish()) {
        throw std::runtime_error("Missing start or finish job");
    }

    if (!graph_.is_connected()) {
        throw std::runtime_error("Disconnected graph");
    }

    for (const auto& job : config.get_jobs()) {
        remaining_dependencies_[job.id] = job.dependencies.size();
        if (job.dependencies.empty()) {
            ready_jobs_.push_back(job.id);
        }
    }

    try {
        for (const auto& [name, degree] : config.get_semaphores()) {
            if (sem_init(&semaphores_[name], 0, degree) == -1) {
                int error = errno;
                semaphores_.erase(name);
                throw std::system_error(error, std::generic_category(), "sem_init");
            }
        }
    } catch (...) {
        destroy_semaphores();
        throw;
    }
}

Scheduler::~Scheduler() {
    destroy_semaphores();
}

void Scheduler::destroy_semaphores() noexcept {
    for (auto& [name, semaphore] : semaphores_) {
        sem_destroy(&semaphore);
    }
}

bool Scheduler::run() {
    while (!ready_jobs_.empty() || processes_.count() != 0) {
        while (auto result = processes_.poll()) {
            auto [id, success] = *result;

            if (!success) {
                processes_.terminate_all();
                std::cerr << "Job " << id << " failed\n";
                return false;
            }

            complete_job(id);
        }

        if (processes_.count() < static_cast<std::size_t>(max_jobs_) && start_ready_job()) {
            continue;
        }

        if (processes_.count() != 0) {
            processes_.wait_any();
        }
    }

    return true;
}

bool Scheduler::try_acquire(const Job& job) {
    if (job.semaphore.empty()) {
        return true;
    }

    auto& semaphore = semaphores_.at(job.semaphore);

    while (sem_trywait(&semaphore) == -1) {
        if (errno == EAGAIN) {
            return false;
        }

        if (errno != EINTR) {
            throw std::system_error(errno, std::generic_category(), "sem_trywait");
        }
    }

    return true;
}

void Scheduler::release(const Job& job) {
    if (!job.semaphore.empty() && sem_post(&semaphores_.at(job.semaphore)) == -1) {
        throw std::system_error(errno, std::generic_category(), "sem_post");
    }
}

bool Scheduler::start_ready_job() {
    std::size_t pending = ready_jobs_.size();

    while (pending > 0) {
        --pending;

        int id = ready_jobs_.front();
        ready_jobs_.pop_front();

        const Job& job = graph_.get_job(id);
        if (!try_acquire(job)) {
            ready_jobs_.push_back(id);
            continue;
        }

        processes_.start(job);
        return true;
    }

    return false;
}

void Scheduler::complete_job(int id) {
    release(graph_.get_job(id));

    for (int next : graph_.get_dependents(id)) {
        if (--remaining_dependencies_.at(next) == 0) {
            ready_jobs_.push_back(next);
        }
    }
}
