#pragma once

#include <string>
#include <vector>

struct Job {
    int id = 0;
    std::string command;
    std::vector<std::string> args;

    std::vector<int> dependencies;
    std::string semaphore;
};
