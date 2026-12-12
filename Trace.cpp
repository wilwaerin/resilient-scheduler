#include "Trace.h"

#include <stdexcept>

namespace
{
    // Escape text fields using CSV double-quote rules.
    std::string csvText(const std::string& text)
    {
        std::string result = "\"";

        for (char character : text)
        {
            if (character == '"')
            {
                result += '"';
            }

            result += character;
        }

        result += '"';
        return result;
    }

    std::string jobStateName(JobState state)
    {
        switch (state)
        {
        case JobState::NotArrived:
            return "NotArrived";

        case JobState::Ready:
            return "Ready";

        case JobState::Running:
            return "Running";

        case JobState::Completed:
            return "Completed";
        }

        throw std::invalid_argument("Unknown job state.");
    }
}

void writeTraceHeader(std::ostream& output)
{
    output << "tick,phase,entity,id,state,worker_id,"
        << "remaining_ticks,waiting_ticks,completion_tick,"
        << "busy_ticks,available_ticks\n";
}

void writeTraceSnapshot(
    std::ostream& output,
    int tick,
    const std::string& phase,
    const std::vector<Job>& jobs,
    const std::vector<Worker>& workers)
{
    // Record every job, including jobs that have not arrived yet.
    for (std::size_t i = 0; i < jobs.size(); ++i)
    {
        const Job& job = jobs[i];
        std::string assignedWorker;

        for (const Worker& worker : workers)
        {
            if (worker.currentJobIndex.has_value() &&
                worker.currentJobIndex.value() == i)
            {
                assignedWorker = worker.id;
                break;
            }
        }

        output << tick << ','
            << csvText(phase) << ','
            << "job,"
            << csvText(job.id) << ','
            << csvText(jobStateName(job.state)) << ','
            << csvText(assignedWorker) << ','
            << job.remainingTicks << ','
            << job.waitingTicks << ','
            << job.completionTick
            << ",,\n";
    }

    // Record worker availability and cumulative counters.
    for (const Worker& worker : workers)
    {
        std::string state;

        if (!worker.available)
        {
            state = "Failed";
        }
        else if (worker.currentJobIndex.has_value())
        {
            state = "Busy";
        }
        else
        {
            state = "Idle";
        }

        output << tick << ','
            << csvText(phase) << ','
            << "worker,"
            << csvText(worker.id) << ','
            << csvText(state) << ','
            << csvText(worker.id)
            << ",,,,"
            << worker.busyTicks << ','
            << worker.availableTicks
            << '\n';
    }

    if (!output)
    {
        throw std::runtime_error("Failed to write trace snapshot.");
    }
}