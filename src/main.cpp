#include "config.hpp"
#include "scheduler.hpp"

#include <charconv>
#include <csignal>
#include <system_error>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: dag-scheduler <config.json> <max_jobs>\n";
        return 1;
    }

    std::string_view limit = argv[2];
    int max_jobs = 0;
    auto end = limit.data() + limit.size();

    auto [ptr, error] = std::from_chars(limit.data(), end, max_jobs);

    if (error != std::errc{} || ptr != end || max_jobs <= 0) {
        std::cerr << "Expected a positive job limit\n";
        return 1;
    }

    try {
        Config config(argv[1]);
        Scheduler scheduler(config, max_jobs);

        return scheduler.run() ? 0 : 1;
    } catch (const std::system_error& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return error.code() == std::errc::interrupted ? 128 + SIGINT : 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
