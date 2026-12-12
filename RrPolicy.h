#pragma once

#include "Job.h"
#include "Worker.h"

#include <vector>
#include <deque>
#include <optional>
#include <cstddef>

std::optional<std::size_t> selectRrJob(
	const std::vector<Job>& jobs,
	const Worker& worker,
	std::deque<std::size_t>& readyQueue
);
