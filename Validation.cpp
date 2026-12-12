#include "Validation.h"

#include <stdexcept>
#include <limits>

void validateSimulationInputs(
    const std::vector<Job>& jobs,
    const std::vector<Worker>& workers,
    const std::vector<FailureEvent>& failures,
    SchedulingPolicy schedulingPolicy,
    int quantumTicks
)
{
    // Validate failure events before starting the simulation.
    for (std::size_t i = 0; i < failures.size(); i++)
    {
        const FailureEvent& failure = failures[i];

        if (failure.startTick < 0)
        {
            throw std::invalid_argument(
                "Failure for worker " + failure.workerId +
                ": start tick cannot be negative."
            );
        }

        if (failure.durationTicks <= 0)
        {
            throw std::invalid_argument(
                "Failure for worker " + failure.workerId +
                ": duration must be greater than zero."
            );
        }

        // Check the sum without performing an overflowing addition.
        if (failure.startTick >
            std::numeric_limits<int>::max() - failure.durationTicks)
        {
            throw std::invalid_argument(
                "Failure for worker " + failure.workerId +
                ": end tick exceeds the supported integer range."
            );
        }

        bool workerExists = false;

        for (std::size_t w = 0; w < workers.size(); w++)
        {
            if (failure.workerId == workers[w].id)
            {
                workerExists = true;
                break;
            }
        }

        if (!workerExists)
        {
            throw std::invalid_argument(
                "Failure references an unknown worker ID: " +
                failure.workerId
            );
        }
    }

    // Reject empty or duplicate worker IDs.
    for (std::size_t w = 0; w < workers.size(); w++)
    {
        if (workers[w].id.empty())
        {
            throw std::invalid_argument(
                "Worker ID cannot be empty."
            );
        }

        for (std::size_t other = w + 1; other < workers.size(); other++)
        {
            if (workers[w].id == workers[other].id)
            {
                throw std::invalid_argument(
                    "Duplicate worker ID: " + workers[w].id
                );
            }
        }
    }

    // Reject empty or duplicate job IDs.
    for (std::size_t i = 0; i < jobs.size(); i++)
    {
        if (jobs[i].id.empty())
        {
            throw std::invalid_argument(
                "Job ID cannot be empty."
            );
        }

        for (std::size_t other = i + 1; other < jobs.size(); other++)
        {
            if (jobs[i].id == jobs[other].id)
            {
                throw std::invalid_argument(
                    "Duplicate job ID: " + jobs[i].id
                );
            }
        }
    }

    

    // Reject invalid time quantum values for Round Robin.
    if (schedulingPolicy == SchedulingPolicy::RR && quantumTicks <= 0)
    {
        throw std::invalid_argument(
            "Round Robin quantum must be greater than zero."
        );
    }

    // Jobs require at least one worker.
    if (!jobs.empty() && workers.empty())
    {
        throw std::invalid_argument(
            "Cannot simulate jobs without workers."
        );
    }

    // Validate worker memory capacities.
    for (std::size_t w = 0; w < workers.size(); w++)
    {
        if (workers[w].memoryCapacity <= 0)
        {
            throw std::invalid_argument(
                "Worker " + workers[w].id +
                ": memory capacity must be greater than zero."
            );
        }
    }

    // Validate job input values.
    for (std::size_t i = 0; i < jobs.size(); i++)
    {
        if (jobs[i].arrivalTick < 0)
        {
            throw std::invalid_argument(
                "Job " + jobs[i].id +
                ": arrival tick cannot be negative."
            );
        }

        if (jobs[i].durationTicks <= 0)
        {
            throw std::invalid_argument(
                "Job " + jobs[i].id +
                ": duration must be greater than zero."
            );
        }

        if (jobs[i].memoryUnits <= 0)
        {
            throw std::invalid_argument(
                "Job " + jobs[i].id +
                ": memory requirement must be greater than zero."
            );
        }

        // Priority 1 is the highest supported priority.
        if (jobs[i].priority < 1)
        {
            throw std::invalid_argument(
                "Job " + jobs[i].id +
                ": priority must be at least 1."
            );
        }
    }

    // Check whether each job can fit on at least one worker.
    for (std::size_t i = 0; i < jobs.size(); i++)
    {
        bool fitsAnyWorker = false;

        for (std::size_t w = 0; w < workers.size(); w++)
        {
            if (jobs[i].memoryUnits <= workers[w].memoryCapacity)
            {
                fitsAnyWorker = true;
                break;
            }
        }

        if (!fitsAnyWorker)
        {
            throw UnschedulableWorkload(
                "Unschedulable workload: job " + jobs[i].id +
                " exceeds every worker's memory capacity."
            );
        }
    }
}