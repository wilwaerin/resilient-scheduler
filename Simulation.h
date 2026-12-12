#pragma once

#include "Job.h"
#include "Worker.h"
#include "FailureEvent.h"
#include "RecoveryMode.h"
#include "SchedulingPolicy.h"

#include <vector>
#include <cstddef>
#include <ostream>

void runSimulation(
    std::vector<Job>& jobs,
    std::vector<Worker>& workers,
    int& tick,
    std::size_t& completedJobs,
    const std::vector<FailureEvent>& failures,
    RecoveryMode recoveryMode,
    SchedulingPolicy schedulingPolicy,
    int quantumTicks,
    std::ostream* traceOutput = nullptr
);