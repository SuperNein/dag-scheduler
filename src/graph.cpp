#include "graph.hpp"

#include <queue>
#include <set>
#include <stdexcept>

Graph::Graph(const std::vector<Job>& jobs) {
    for (const auto& job : jobs) {
        if (!jobs_.emplace(job.id, job).second) {
            throw std::runtime_error("Duplicate job: " + std::to_string(job.id));
        }

        dependents_.try_emplace(job.id);
    }

    for (const auto& job : jobs) {
        std::set<int> seen;

        for (int id : job.dependencies) {
            if (!jobs_.contains(id)) {
                throw std::runtime_error("Unknown dependency: " + std::to_string(id));
            }

            if (!seen.insert(id).second) {
                throw std::runtime_error("Duplicate dependency in job " + std::to_string(job.id));
            }

            dependents_.at(id).push_back(job.id);
        }
    }
}

bool Graph::has_cycle() const {
    std::map<int, std::size_t> remaining;
    std::queue<int> ready;

    for (const auto& [id, job] : jobs_) {
        remaining[id] = job.dependencies.size();
        if (job.dependencies.empty()) {
            ready.push(id);
        }
    }

    std::size_t visited = 0;

    while (!ready.empty()) {
        int id = ready.front();
        ready.pop();
        ++visited;

        for (int next : get_dependents(id)) {
            if (--remaining.at(next) == 0) {
                ready.push(next);
            }
        }
    }

    return visited != jobs_.size();
}

bool Graph::is_connected() const {
    if (jobs_.empty()) {
        return false;
    }

    std::set<int> visited;
    std::queue<int> pending;
    pending.push(jobs_.begin()->first);

    while (!pending.empty()) {
        int id = pending.front();
        pending.pop();

        if (!visited.insert(id).second) {
            continue;
        }

        for (int previous : get_job(id).dependencies) {
            pending.push(previous);
        }

        for (int next : get_dependents(id)) {
            pending.push(next);
        }
    }

    return visited.size() == jobs_.size();
}

bool Graph::has_start_and_finish() const {
    bool start = false;
    bool finish = false;

    for (const auto& [id, job] : jobs_) {
        start = start || job.dependencies.empty();
        finish = finish || get_dependents(id).empty();
    }

    return start && finish;
}

const Job& Graph::get_job(int id) const {
    return jobs_.at(id);
}

const std::vector<int>& Graph::get_dependents(int id) const {
    return dependents_.at(id);
}
