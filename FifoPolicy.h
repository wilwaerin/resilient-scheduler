#pragma once

#include "Job.h"
#include "Worker.h"

#include <vector>
#include<optional>
#include <cstddef>

std::optional<std::size_t> selectFifoJob(const std::vector<Job>& jobs, const Worker& worker);