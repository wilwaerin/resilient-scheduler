#include "CommandLine.h"

#include <charconv>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_set>

namespace
{
    // Read the value following a command-line option.
    std::string readOptionValue(
        int& index,
        int argc,
        char* argv[],
        const std::string& option)
    {
        if (index + 1 >= argc)
        {
            throw std::invalid_argument(
                "Missing value for option: " + option);
        }

        const std::string value = argv[index + 1];

        if (value.empty() || value.starts_with("--"))
        {
            throw std::invalid_argument(
                "Missing value for option: " + option);
        }

        ++index;
        return value;
    }

    // Reject partial numbers, invalid text and overflow.
    long long parseIntegerOption(
        const std::string& text,
        const std::string& option)
    {
        long long value = 0;

        const char* begin = text.data();
        const char* end = begin + text.size();

        const auto result = std::from_chars(begin, end, value);

        if (result.ec != std::errc{} || result.ptr != end)
        {
            throw std::invalid_argument(
                "Invalid integer for " + option + ": " + text);
        }

        return value;
    }
}

SimulationConfig parseCommandLine(int argc, char* argv[])
{
    SimulationConfig config;

    // Reject repeated options instead of silently overwriting them.
    std::unordered_set<std::string> seenOptions;

    for (int i = 1; i < argc; ++i)
    {
        const std::string option = argv[i];

        if (!seenOptions.insert(option).second)
        {
            throw std::invalid_argument(
                "Repeated command-line option: " + option);
        }

        if (option == "--help")
        {
            config.showHelp = true;
        }
        else if (option == "--workers")
        {
            config.workersFile =
                readOptionValue(i, argc, argv, option);
        }
        else if (option == "--jobs")
        {
            config.jobsFile =
                readOptionValue(i, argc, argv, option);
        }
        else if (option == "--failures")
        {
            config.failuresFile =
                readOptionValue(i, argc, argv, option);
        }
        else if (option == "--policy")
        {
            const std::string value =
                readOptionValue(i, argc, argv, option);

            if (value == "fifo")
            {
                config.policy = SchedulingPolicy::FIFO;
            }
            else if (value == "sjf")
            {
                config.policy = SchedulingPolicy::SJF;
            }
            else if (value == "round-robin" || value == "rr")
            {
                config.policy = SchedulingPolicy::RR;
            }
            else if (value == "priority" || value == "pp")
            {
                config.policy = SchedulingPolicy::PP;
            }
            else
            {
                throw std::invalid_argument(
                    "Unknown policy for --policy: " + value +
                    ". Use fifo, sjf, round-robin or priority.");
            }
        }
        else if (option == "--recovery")
        {
            const std::string value =
                readOptionValue(i, argc, argv, option);

            if (value == "resume")
            {
                config.recoveryMode = RecoveryMode::Resume;
            }
            else if (value == "restart")
            {
                config.recoveryMode = RecoveryMode::Restart;
            }
            else
            {
                throw std::invalid_argument(
                    "Unknown recovery mode for --recovery: " +
                    value + ". Use resume or restart.");
            }
        }
        else if (option == "--quantum")
        {
            const std::string text =
                readOptionValue(i, argc, argv, option);

            const long long value = parseIntegerOption(text, option);

            if (value < 1 ||
                value > std::numeric_limits<int>::max())
            {
                throw std::invalid_argument(
                    "--quantum must be between 1 and " +
                    std::to_string(std::numeric_limits<int>::max()) +
                    ".");
            }

            config.quantumTicks = static_cast<int>(value);
        }
        else if (option == "--seed")
        {
            const std::string text =
                readOptionValue(i, argc, argv, option);

            const long long value = parseIntegerOption(text, option);

            if (value < 0 ||
                value > std::numeric_limits<unsigned int>::max())
            {
                throw std::invalid_argument(
                    "--seed must be between 0 and " +
                    std::to_string(
                        std::numeric_limits<unsigned int>::max()) +
                    ".");
            }

            config.seed = static_cast<unsigned int>(value);
        }
        else if (option == "--trace")
        {
            config.traceFilePath =
                readOptionValue(i, argc, argv, option);
        }
        else if (option == "--no-trace")
        {
            config.traceEnabled = false;
        }
        else if (option == "--summary")
        {
            config.summaryFilePath =
                readOptionValue(i, argc, argv, option);
        }
        else
        {
            throw std::invalid_argument(
                "Unknown command-line option: " + option +
                ". Use --help for supported options.");
        }
    }

    if (seenOptions.contains("--trace") &&
        seenOptions.contains("--no-trace"))
    {
        throw std::invalid_argument(
            "Use either --trace or --no-trace, not both.");
    }

    // Help does not require input files.
    if (config.showHelp)
    {
        return config;
    }

    if (config.workersFile.empty())
    {
        throw std::invalid_argument(
            "Missing required option: --workers");
    }

    if (config.jobsFile.empty())
    {
        throw std::invalid_argument(
            "Missing required option: --jobs");
    }

    return config;
}

void printCommandLineHelp(std::ostream& output)
{
    output
        << "Resilient Scheduler\n\n"
        << "Usage:\n"
        << "  coursework.exe\n"
        << "  coursework.exe --help\n"
        << "  coursework.exe --workers FILE --jobs FILE [OPTIONS]\n\n"

        << "No arguments: open the interactive menu.\n"
        << "With arguments: run without the menu.\n\n"

        << "Required input options:\n"
        << "  --workers FILE       Worker CSV file.\n"
        << "  --jobs FILE          Job CSV file.\n\n"

        << "Optional settings:\n"
        << "  --failures FILE      Failure CSV; omitted means no failures.\n"
        << "  --policy NAME        fifo, sjf, round-robin, priority.\n"
        << "                       Aliases: rr, pp. Default: fifo.\n"
        << "  --recovery MODE      resume or restart. Default: resume.\n"
        << "  --quantum N          Positive RR quantum. Default: 2.\n"
        << "  --seed N             Non-negative unsigned integer.\n"
        << "                       Default: 8501. Recorded for reproducibility;\n"
        << "                       fixed CSV simulation uses no randomness.\n"
        << "  --trace FILE         Save CSV trace to this path.\n"
        << "  --no-trace           Disable trace recording.\n"
        << "  --summary FILE       Save summary to this path.\n"
        << "  --help               Show this help.\n\n"

        << "Trace recording is enabled by default.\n"
        << "Unspecified output paths are generated under results/.\n"
        << "Paths are relative to the current working directory.\n"
        << "Put paths containing spaces inside double quotes.\n";
}