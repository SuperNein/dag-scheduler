#pragma once

#include "job.hpp"

#include <map>
#include <vector>

class Graph {
public:
    explicit Graph(const std::vector<Job>& jobs);

    bool has_cycle() const;
    bool is_connected() const;
    bool has_start_and_finish() const;

    const Job& get_job(int id) const;
    const std::vector<int>& get_dependents(int id) const;

private:
    std::map<int, Job> jobs_;
    std::map<int, std::vector<int>> dependents_;
};
