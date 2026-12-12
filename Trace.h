#pragma once

#include "Job.h"
#include "Worker.h"

#include <ostream>
#include <string>
#include <vector>

void writeTraceHeader(std::ostream& output);

void writeTraceSnapshot(
    std::ostream& output,
    int tick,
    const std::string& phase,
    const std::vector<Job>& jobs,
    const std::vector<Worker>& workers
);