#pragma once

#include "Job.h"
#include "Worker.h"
#include "SchedulingPolicy.h"
#include "RecoveryMode.h"

#include <string>
#include <vector>
#include <cstddef>
#include <iostream>

void printReport(
    const std::vector<Job>& jobs,
    const std::vector<Worker>& workers,
    int tick,
    std::size_t completedJobs,
    std::ostream& output = std::cout
);

std::string policyName(SchedulingPolicy policy);
std::string recoveryName(RecoveryMode recoveryMode);