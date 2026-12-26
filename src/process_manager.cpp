#include "process_manager.hpp"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <system_error>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {

void stop_process(pid_t pid) noexcept {
    kill(-pid, SIGKILL);
    kill(pid, SIGKILL);
}

void reap_process(pid_t pid) noexcept {
    while (waitpid(pid, nullptr, 0) == -1 && errno == EINTR) {
    }
}

} // namespace

ProcessManager::ProcessManager() {
    sigemptyset(&signals_);
    sigaddset(&signals_, SIGINT);
    sigaddset(&signals_, SIGCHLD);

    if (sigprocmask(SIG_BLOCK, &signals_, &previous_mask_) == -1) {
        throw std::system_error(errno, std::generic_category(), "sigprocmask");
    }
}

ProcessManager::~ProcessManager() {
    terminate_all();
    sigprocmask(SIG_SETMASK, &previous_mask_, nullptr);
}

void ProcessManager::start(const Job& job) {
    std::vector<char*> args;
    args.push_back(const_cast<char*>(job.command.c_str()));

    for (const auto& arg : job.args) {
        args.push_back(const_cast<char*>(arg.c_str()));
    }

    args.push_back(nullptr);

    pid_t pid = fork();
    if (pid == -1) {
        throw std::system_error(errno, std::generic_category(), "fork");
    }

    if (pid == 0) {
        if (setpgid(0, 0) == -1) {
            std::perror("setpgid");
            _exit(126);
        }

        if (sigprocmask(SIG_SETMASK, &previous_mask_, nullptr) == -1) {
            std::perror("sigprocmask");
            _exit(126);
        }

        execvp(args.front(), args.data());
        std::perror(args.front());
        _exit(127);
    }

    try {
        job_by_pid_.emplace(pid, job.id);
    } catch (...) {
        stop_process(pid);
        reap_process(pid);
        throw;
    }
}

std::optional<std::pair<int, bool>> ProcessManager::poll() {
    sigset_t interrupt;
    sigemptyset(&interrupt);
    sigaddset(&interrupt, SIGINT);

    timespec timeout{};
    if (sigtimedwait(&interrupt, nullptr, &timeout) == SIGINT) {
        throw std::system_error(EINTR, std::generic_category(), "SIGINT");
    }

    if (errno != EAGAIN && errno != EINTR) {
        throw std::system_error(errno, std::generic_category(), "sigtimedwait");
    }

    if (job_by_pid_.empty()) {
        return std::nullopt;
    }

    int status = 0;
    pid_t pid;
    do {
        pid = waitpid(-1, &status, WNOHANG);
    } while (pid == -1 && errno == EINTR);

    if (pid == -1) {
        throw std::system_error(errno, std::generic_category(), "waitpid");
    }

    if (pid == 0) {
        return std::nullopt;
    }

    int id = job_by_pid_.at(pid);
    job_by_pid_.erase(pid);

    bool success = WIFEXITED(status) && WEXITSTATUS(status) == 0;
    if (!success) {
        kill(-pid, SIGKILL);
    }

    return std::pair{id, success};
}

void ProcessManager::wait_any() {
    int signal = 0;
    int error = sigwait(&signals_, &signal);
    if (error != 0) {
        throw std::system_error(error, std::generic_category(), "sigwait");
    }

    if (signal == SIGINT) {
        throw std::system_error(EINTR, std::generic_category(), "SIGINT");
    }
}

void ProcessManager::terminate_all() noexcept {
    for (const auto& [pid, id] : job_by_pid_) {
        stop_process(pid);
    }

    for (const auto& [pid, id] : job_by_pid_) {
        reap_process(pid);
    }

    job_by_pid_.clear();
}

std::size_t ProcessManager::count() const {
    return job_by_pid_.size();
}
