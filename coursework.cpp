#include "Job.h"
#include "Worker.h"
#include "FailureEvent.h"
#include "Simulation.h"
#include "Validation.h"
#include "Report.h"
#include "CsvReader.h"
#include "ConsoleMenu.h"
#include "CommandLine.h"
#include "Trace.h"

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

int main(int argc, char* argv[])
{
    try
    {
        // Choose interactive or command-line configuration.
        SimulationConfig config;

        if (argc == 1)
        {
            config = showSimulationMenu();

            config.jobsFile = config.dataFolder + "jobs.csv";
            config.workersFile = config.dataFolder + "workers.csv";
            config.failuresFile = config.dataFolder + "failures.csv";
        }
        else
        {
            config = parseCommandLine(argc, argv);
        }

        if (config.showHelp)
        {
            printCommandLineHelp(std::cout);
            return 0;
        }

        int tick = 0;
        std::size_t completedJobs = 0;

        // Read the entire workload before running or creating outputs.
        std::vector<Job> jobs = readJobsCsv(config.jobsFile);
        std::vector<Worker> workers = readWorkersCsv(config.workersFile);

        std::vector<FailureEvent> failures;

        if (!config.failuresFile.empty())
        {
            failures = readFailuresCsv(config.failuresFile);
        }

        // Validate before opening output files or changing simulation state.
        try
        {
            validateSimulationInputs(
                jobs,
                workers,
                failures,
                config.policy,
                config.quantumTicks
            );
        }
        catch (const UnschedulableWorkload& error)
        {
            std::cout << "\n========== WORKLOAD RESULT ==========\n";
            std::cout << "Status               : IMPOSSIBLE\n";
            std::cout << "Reason               : " << error.what() << "\n";
            std::cout << "Completed jobs       : 0\n";
            std::cout << "Uncompleted jobs     : " << jobs.size() << "\n";
            std::cout << "Makespan             : N/A (no jobs executed)\n";
            std::cout << "Policy               : "
                << policyName(config.policy) << "\n";
            std::cout << "Recovery             : "
                << recoveryName(config.recoveryMode) << "\n";
            std::cout << "Jobs file            : " << config.jobsFile << "\n";
            std::cout << "Workers file         : " << config.workersFile << "\n";

            // Exit code 2 means a well-formed but impossible workload.
            return 2;
        }

        std::cout << "\nPolicy: " << policyName(config.policy) << "\n";
        std::cout << "Recovery: "
            << recoveryName(config.recoveryMode) << "\n";

        if (config.policy == SchedulingPolicy::RR)
        {
            std::cout << "Quantum: " << config.quantumTicks << "\n";
        }

        std::cout << "Jobs file: " << config.jobsFile << "\n";
        std::cout << "Workers file: " << config.workersFile << "\n";
        std::cout << "Loaded jobs: " << jobs.size() << "\n";
        std::cout << "Loaded workers: " << workers.size() << "\n";
        std::cout << "Loaded failures: " << failures.size() << "\n\n";

        // Derive default output names from the jobs file's folder.
        const std::filesystem::path jobsPath(config.jobsFile);

        std::string workloadName =
            jobsPath.parent_path().filename().string();

        if (workloadName.empty() ||
            workloadName == "." ||
            workloadName == "..")
        {
            workloadName = "custom";
        }

        std::string runName =
            policyName(config.policy) + "_" +
            recoveryName(config.recoveryMode);

        if (config.policy == SchedulingPolicy::RR)
        {
            runName += "_q" + std::to_string(config.quantumTicks);
        }

        const std::filesystem::path outputFolder =
            std::filesystem::path("results") / workloadName;

        // Explicit command-line output paths override generated paths.
        std::filesystem::path summaryPath =
            config.summaryFilePath.empty()
            ? outputFolder / (runName + "_summary.txt")
            : std::filesystem::path(config.summaryFilePath);

        std::filesystem::path tracePath =
            config.traceFilePath.empty()
            ? outputFolder / (runName + "_trace.csv")
            : std::filesystem::path(config.traceFilePath);

        // Detect aliases such as relative paths, symlinks and hard links.
        const auto sameFile = [](
            const std::filesystem::path& first,
            const std::filesystem::path& second)
            {
                if (std::filesystem::exists(first) &&
                    std::filesystem::exists(second))
                {
                    return std::filesystem::equivalent(first, second);
                }

                return std::filesystem::weakly_canonical(first) ==
                    std::filesystem::weakly_canonical(second);
            };

        // Output files must never overwrite input files.
        std::vector<std::string> inputPaths = {
            config.jobsFile,
            config.workersFile
        };

        if (!config.failuresFile.empty())
        {
            inputPaths.push_back(config.failuresFile);
        }

        for (const std::string& inputPath : inputPaths)
        {
            if (sameFile(summaryPath, inputPath) ||
                (config.traceEnabled && sameFile(tracePath, inputPath)))
            {
                throw std::invalid_argument(
                    "Output path would overwrite an input file: " +
                    inputPath);
            }
        }

        if (config.traceEnabled && sameFile(tracePath, summaryPath))
        {
            throw std::invalid_argument(
                "Trace and summary must use different output files.");
        }

        // Create parent directories for either default or custom paths.
        const auto createParentDirectory =
            [](const std::filesystem::path& path)
            {
                if (!path.parent_path().empty())
                {
                    std::filesystem::create_directories(path.parent_path());
                }
            };

        createParentDirectory(summaryPath);

        if (config.traceEnabled)
        {
            createParentDirectory(tracePath);
        }

        std::ofstream summaryFile(summaryPath);

        if (!summaryFile.is_open())
        {
            throw std::runtime_error(
                "Cannot open summary file: " + summaryPath.string());
        }

        std::ofstream traceFile;
        std::ostream* traceOutput = nullptr;

        if (config.traceEnabled)
        {
            traceFile.open(tracePath);

            if (!traceFile.is_open())
            {
                throw std::runtime_error(
                    "Cannot open trace file: " + tracePath.string());
            }

            writeTraceHeader(traceFile);
            traceOutput = &traceFile;
        }

        // Run the same engine for both input interfaces.
        runSimulation(
            jobs,
            workers,
            tick,
            completedJobs,
            failures,
            config.recoveryMode,
            config.policy,
            config.quantumTicks,
            traceOutput
        );

        if (config.traceEnabled)
        {
            traceFile.close();

            if (!traceFile)
            {
                throw std::runtime_error(
                    "Failed to write trace file: " + tracePath.string());
            }

            std::cout << "\nTrace saved to: "
                << tracePath.string() << "\n";
        }
        else
        {
            std::cout << "\nTrace recording disabled.\n";
        }

        printReport(jobs, workers, tick, completedJobs);

        // Record all settings needed to identify the run.
        summaryFile << "========== RUN CONFIGURATION ==========\n";
        summaryFile << "Policy: " << policyName(config.policy) << "\n";
        summaryFile << "Recovery: "
            << recoveryName(config.recoveryMode) << "\n";

        if (config.policy == SchedulingPolicy::RR)
        {
            summaryFile << "Quantum: " << config.quantumTicks << "\n";
        }

        summaryFile << "Trace: "
            << (config.traceEnabled ? "Enabled" : "Disabled")
            << "\n";

        summaryFile << "Jobs file: " << config.jobsFile << "\n";
        summaryFile << "Workers file: " << config.workersFile << "\n";

        summaryFile << "Failures file: "
            << (config.failuresFile.empty()
                ? "(none)"
                : config.failuresFile)
            << "\n";

        summaryFile << "Seed: " << config.seed
            << " (recorded; fixed CSV simulation uses no randomness)"
            << "\n\n";

        printReport(jobs, workers, tick, completedJobs, summaryFile);

        summaryFile.close();

        if (!summaryFile)
        {
            throw std::runtime_error(
                "Failed to write summary file: " + summaryPath.string());
        }

        std::cout << "\nSummary saved to: "
            << summaryPath.string() << "\n";

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
}