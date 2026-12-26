#include "config.hpp"

#include <fstream>
#include <cstdint>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <utility>

namespace {

using Json = nlohmann::json;

int read_number(const Json& value) {
    if (value.is_number_unsigned()) {
        auto number = value.get<std::uint64_t>();
        if (std::in_range<int>(number)) {
            return static_cast<int>(number);
        }
    } else if (value.is_number_integer()) {
        auto number = value.get<std::int64_t>();
        if (std::in_range<int>(number)) {
            return static_cast<int>(number);
        }
    }

    throw std::runtime_error("Expected an integer in int range");
}

std::string read_string(const Json& value) {
    auto text = value.get<std::string>();
    if (text.find('\0') != std::string::npos) {
        throw std::runtime_error("Unexpected null character");
    }

    return text;
}

Job read_job(const Json& data) {
    Job job;
    job.id = read_number(data.at("id"));
    job.command = read_string(data.at("command"));

    if (job.command.empty()) {
        throw std::runtime_error("Empty command");
    }

    if (data.contains("args")) {
        for (const auto& arg : data.at("args").get_ref<const Json::array_t&>()) {
            job.args.push_back(read_string(arg));
        }
    }

    if (data.contains("dependencies")) {
        for (const auto& id : data.at("dependencies").get_ref<const Json::array_t&>()) {
            job.dependencies.push_back(read_number(id));
        }
    }

    if (data.contains("semaphore")) {
        job.semaphore = read_string(data.at("semaphore"));
        if (job.semaphore.empty()) {
            throw std::runtime_error("Empty semaphore name");
        }
    }

    return job;
}

} // namespace

Config::Config(const std::string& filename) {
    std::ifstream input(filename);
    if (!input) {
        throw std::runtime_error("Cannot open " + filename);
    }

    auto config = Json::parse(input);

    if (config.contains("semaphores")) {
        const auto& limits = config.at("semaphores").get_ref<const Json::object_t&>();

        for (const auto& [name, value] : limits) {
            int degree = read_number(value);
            if (name.empty() || degree <= 0) {
                throw std::runtime_error("Invalid semaphore: " + name);
            }

            semaphores_.emplace(name, degree);
        }
    }

    for (const auto& data : config.at("jobs").get_ref<const Json::array_t&>()) {
        Job job = read_job(data);
        if (!job.semaphore.empty() && !semaphores_.contains(job.semaphore)) {
            throw std::runtime_error("Unknown semaphore: " + job.semaphore);
        }

        jobs_.push_back(std::move(job));
    }
}

const std::vector<Job>& Config::get_jobs() const {
    return jobs_;
}

const std::map<std::string, int>& Config::get_semaphores() const {
    return semaphores_;
}
