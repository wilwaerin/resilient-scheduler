#pragma once

#include "Job.h"
#include "Worker.h"
#include "FailureEvent.h"

#include <string>
#include <vector>

std::vector<Job> readJobsCsv(const std::string& filePath);

std::vector<Worker> readWorkersCsv(const std::string& filePath);

std::vector<FailureEvent> readFailuresCsv(const std::string& filePath);