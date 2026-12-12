#include "ConsoleMenu.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>


namespace
{
    // Read a whole number within the allowed range.
    int readInteger(
        const std::string& prompt,
        int minimum,
        int maximum)
    {
        while (true)
        {
            std::cout << prompt;

            std::string line;

            if (!std::getline(std::cin, line))
            {
                throw std::runtime_error("Console input ended.");
            }

            std::istringstream input(line);

            int value = 0;
            char extraCharacter = '\0';

            if ((input >> value) &&
                !(input >> extraCharacter) &&
                value >= minimum &&
                value <= maximum)
            {
                return value;
            }

            std::cout << "Invalid input. Enter a whole number from "
                << minimum << " to " << maximum << ".\n";
        }
    }
}

SimulationConfig showSimulationMenu()
{
    SimulationConfig config;

    // Select the workload.
    std::cout << "\n========== WORKLOAD SELECTION ==========\n";
    std::cout << "1. Arrival bursts\n";
    std::cout << "2. Mixed durations\n";
    std::cout << "3. Memory pressure\n";
    std::cout << "4. Deadlines and priorities\n";
    std::cout << "5. Failure recovery\n";
    std::cout << "6. Custom workload folder\n";

    const int workloadChoice =
        readInteger("Select workload (1-6): ", 1, 6);

    switch (workloadChoice)
    {
    case 1:
        config.dataFolder = "data/assessment/01_arrival_bursts/";
        break;

    case 2:
        config.dataFolder = "data/assessment/02_mixed_durations/";
        break;

    case 3:
        config.dataFolder = "data/assessment/03_memory_pressure/";
        break;

    case 4:
        config.dataFolder = "data/assessment/04_deadlines_priorities/";
        break;

    case 5:
        config.dataFolder = "data/assessment/05_failure_recovery/";
        break;

    case 6:
        while (true)
        {
            std::cout << "Enter folder path without surrounding quotes: ";

            if (!std::getline(std::cin, config.dataFolder))
            {
                throw std::runtime_error("Console input ended.");
            }

            if (config.dataFolder.find_first_not_of(" \t\r") !=
                std::string::npos)
            {
                break;
            }

            std::cout << "Folder path cannot be empty.\n";
        }

        // Allow filenames to be appended to the folder path.
        if (config.dataFolder.back() != '/' &&
            config.dataFolder.back() != '\\')
        {
            config.dataFolder += '/';
        }

        break;
    }

    // Select the scheduling policy.
    std::cout << "\n========== POLICY SELECTION ==========\n";
    std::cout << "1. FIFO\n";
    std::cout << "2. SJF\n";
    std::cout << "3. Round Robin\n";
    std::cout << "4. Priority\n";

    const int policyChoice =
        readInteger("Select policy (1-4): ", 1, 4);

    switch (policyChoice)
    {
    case 1:
        config.policy = SchedulingPolicy::FIFO;
        break;

    case 2:
        config.policy = SchedulingPolicy::SJF;
        break;

    case 3:
        config.policy = SchedulingPolicy::RR;
        break;

    case 4:
        config.policy = SchedulingPolicy::PP;
        break;
    }

    // Select how interrupted jobs recover after a worker failure.
    std::cout << "\n========== RECOVERY SELECTION ==========\n";
    std::cout << "1. Resume\n";
    std::cout << "2. Restart\n";

    const int recoveryChoice =
        readInteger("Select recovery mode (1-2): ", 1, 2);

    config.recoveryMode = (recoveryChoice == 1)
        ? RecoveryMode::Resume
        : RecoveryMode::Restart;

    // Quantum is relevant only to Round Robin.
    if (config.policy == SchedulingPolicy::RR)
    {
        config.quantumTicks = readInteger(
            "Enter RR quantum (greater than zero): ",
            1,
            std::numeric_limits<int>::max());
    }

    // Select whether to save a trace.
    std::cout << "\n========== TRACE RECORDING ==========\n";
    std::cout << "1. Enabled\n";
    std::cout << "2. Disabled\n";

    const int traceChoice =
        readInteger("Save trace (1-2): ", 1, 2);

    config.traceEnabled = (traceChoice == 1);

    // Display the selected settings.
    std::cout << "\n========== SELECTED SETTINGS ==========\n";
    std::cout << "Workload: " << config.dataFolder << "\n";

    switch (config.policy)
    {
    case SchedulingPolicy::FIFO:
        std::cout << "Policy: FIFO\n";
        break;

    case SchedulingPolicy::SJF:
        std::cout << "Policy: SJF\n";
        break;

    case SchedulingPolicy::RR:
        std::cout << "Policy: Round Robin\n";
        std::cout << "Quantum: " << config.quantumTicks << "\n";
        break;

    case SchedulingPolicy::PP:
        std::cout << "Policy: Priority\n";
        break;
    }

    std::cout << "Recovery: "
        << (config.recoveryMode == RecoveryMode::Resume
            ? "Resume"
            : "Restart")
        << "\n\n";

    std::cout << "Trace: "
        << (config.traceEnabled ? "Enabled" : "Disabled")
        << "\n";

    return config;
}