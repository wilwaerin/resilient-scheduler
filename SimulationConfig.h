#pragma once

#include "SchedulingPolicy.h"
#include "RecoveryMode.h"

#include <string>

struct SimulationConfig
{
    // Used by the interactive workload menu.
    std::string dataFolder;

    // Explicit input paths used by the command-line interface.
    std::string jobsFile;
    std::string workersFile;
    std::string failuresFile;

    SchedulingPolicy policy = SchedulingPolicy::FIFO;
    RecoveryMode recoveryMode = RecoveryMode::Resume;

    int quantumTicks = 2;
    bool traceEnabled = true;

    // Empty output paths request automatically generated names.
    std::string traceFilePath;
    std::string summaryFilePath;

    unsigned int seed = 8501;
    bool showHelp = false;
};