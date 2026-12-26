#pragma once

#include "job.hpp"

#include <map>
#include <string>
#include <vector>

class Config {
public:
    explicit Config(const std::string& filename);

    const std::vector<Job>& get_jobs() const;
    const std::map<std::string, int>& get_semaphores() const;

private:
    std::vector<Job> jobs_;
    std::map<std::string, int> semaphores_;
};
