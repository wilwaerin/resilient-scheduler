#pragma once

#include "Job.h"
#include "Worker.h"
#include "FailureEvent.h"
#include "SchedulingPolicy.h"

#include <vector>
#include <stdexcept>

// Distinguish an impossible workload from malformed input.
class UnschedulableWorkload : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

void validateSimulationInputs(
    const std::vector<Job>& jobs,
    const std::vector<Worker>& workers,
    const std::vector<FailureEvent>& failures,
    SchedulingPolicy schedulingPolicy,
    int quantumTicks
);