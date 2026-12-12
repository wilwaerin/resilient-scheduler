#include "CsvReader.h"

#include <charconv>
#include <fstream>
#include <stdexcept>
#include <system_error>

namespace
{
    // Convert an entire CSV field to an integer.
    int parseCsvInteger(
        const std::string& text,
        const std::string& location,
        const std::string& fieldName)
    {
        int value = 0;

        const char* begin = text.data();
        const char* end = begin + text.size();

        const auto result = std::from_chars(begin, end, value);

        if (result.ec != std::errc{} || result.ptr != end)
        {
            throw std::runtime_error(location + "invalid " + fieldName + ".");
        }

        return value;
    }
}


std::vector<Worker> readWorkersCsv(const std::string& filePath)
{
    std::ifstream file(filePath);

    // Check whether the input file can be opened.
    if (!file.is_open())
    {
        throw std::runtime_error("Cannot open file: " + filePath);
    }

    std::vector<Worker> workers;
    std::string line;
    std::size_t lineNumber = 1;

    // Read and validate the header.
    if (!std::getline(file, line))
    {
        throw std::runtime_error(filePath + ": missing header.");
    }

    // Accept Windows line endings.
    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }

    if (line != "worker_id,memory_capacity")
    {
        throw std::runtime_error(filePath + ": line 1: invalid worker header.");
    }

    // Read one worker record per line.
    while (std::getline(file, line))
    {
        ++lineNumber;

        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        const std::string location =
            filePath + ": line " + std::to_string(lineNumber) + ": ";

        const std::size_t commaPosition = line.find(',');

        // Each worker record must contain exactly two fields.
        if (commaPosition == std::string::npos ||
            line.find(',', commaPosition + 1) != std::string::npos)
        {
            throw std::runtime_error(location + "expected two fields.");
        }

        const std::string workerId = line.substr(0, commaPosition);
        const std::string capacityText = line.substr(commaPosition + 1);

        if (workerId.empty())
        {
            throw std::runtime_error(location + "worker ID is empty.");
        }

        const int capacity =
            parseCsvInteger(capacityText, location, "memory capacity");

        workers.push_back(Worker(workerId, capacity));
    }

    if (file.bad())
    {
        throw std::runtime_error("Error while reading file: " + filePath);
    }

    return workers;
}

std::vector<Job> readJobsCsv(const std::string& filePath)
{
    std::ifstream file(filePath);

    if (!file.is_open())
    {
        throw std::runtime_error("Cannot open file: " + filePath);
    }

    std::vector<Job> jobs;
    std::string line;
    std::size_t lineNumber = 1;

    // Read and validate the header.
    if (!std::getline(file, line))
    {
        throw std::runtime_error(filePath + ": missing header.");
    }

    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }

    if (line != "job_id,arrival_tick,duration_ticks,memory_units,priority,deadline_tick")
    {
        throw std::runtime_error(filePath + ": line 1: invalid job header.");
    }

    while (std::getline(file, line))
    {
        ++lineNumber;

        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        const std::string location =
            filePath + ": line " + std::to_string(lineNumber) + ": ";

        // Split the record at each comma, preserving empty fields.
        std::vector<std::string> fields;
        std::size_t start = 0;

        while (true)
        {
            const std::size_t commaPosition = line.find(',', start);

            if (commaPosition == std::string::npos)
            {
                fields.push_back(line.substr(start));
                break;
            }

            fields.push_back(line.substr(start, commaPosition - start));
            start = commaPosition + 1;
        }

        if (fields.size() != 6)
        {
            throw std::runtime_error(location + "expected six fields.");
        }

        if (fields[0].empty())
        {
            throw std::runtime_error(location + "job ID is empty.");
        }

        // Convert the numeric fields using the shared helper.
        const int arrival =
            parseCsvInteger(fields[1], location, "arrival tick");

        const int duration =
            parseCsvInteger(fields[2], location, "duration ticks");

        const int memory =
            parseCsvInteger(fields[3], location, "memory units");

        const int priority =
            parseCsvInteger(fields[4], location, "priority");

        const int deadline =
            parseCsvInteger(fields[5], location, "deadline tick");

        jobs.push_back(
            Job(fields[0], arrival, duration, memory, priority, deadline));
    }

    if (file.bad())
    {
        throw std::runtime_error("Error while reading file: " + filePath);
    }

    return jobs;
}

std::vector<FailureEvent> readFailuresCsv(const std::string& filePath)
{
    std::ifstream file(filePath);

    if (!file.is_open())
    {
        throw std::runtime_error("Cannot open file: " + filePath);
    }

    std::vector<FailureEvent> failures;
    std::string line;
    std::size_t lineNumber = 1;

    // Read and validate the header.
    if (!std::getline(file, line))
    {
        throw std::runtime_error(filePath + ": missing header.");
    }

    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }

    if (line != "worker_id,start_tick,duration_ticks")
    {
        throw std::runtime_error(filePath + ": line 1: invalid failure header.");
    }

    while (std::getline(file, line))
    {
        ++lineNumber;

        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        const std::string location =
            filePath + ": line " + std::to_string(lineNumber) + ": ";

        // Split the record into fields.
        std::vector<std::string> fields;
        std::size_t start = 0;

        while (true)
        {
            const std::size_t commaPosition = line.find(',', start);

            if (commaPosition == std::string::npos)
            {
                fields.push_back(line.substr(start));
                break;
            }

            fields.push_back(line.substr(start, commaPosition - start));
            start = commaPosition + 1;
        }

        if (fields.size() != 3)
        {
            throw std::runtime_error(location + "expected three fields.");
        }

        if (fields[0].empty())
        {
            throw std::runtime_error(location + "worker ID is empty.");
        }

        const int startTick =
            parseCsvInteger(fields[1], location, "failure start tick");

        const int duration =
            parseCsvInteger(fields[2], location, "failure duration ticks");

        failures.push_back(FailureEvent(fields[0], startTick, duration));
    }

    if (file.bad())
    {
        throw std::runtime_error("Error while reading file: " + filePath);
    }

    return failures;
}
