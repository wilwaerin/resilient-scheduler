#include "Report.h"

#include "SchedulingPolicy.h"
#include "RecoveryMode.h"
#include <string>

#include <iostream>
#include <iomanip>
#include <stdexcept>

void printReport(
    const std::vector<Job>& jobs,
    const std::vector<Worker>& workers,
    int tick,
    std::size_t completedJobs,
    std::ostream& output
)
{


    double averageWaitingTicks = 0.0;
    long long totalWaitingTicks = 0;
    int deadLineMisses = 0;
    int makespan = 0;

    output << std::fixed << std::setprecision(2);

    output << "\n========== JOB RESULTS ==========\n";
    for (std::size_t i = 0; i < jobs.size(); i++) {

        int turnaroundTicks;
        bool deadlineMissed;

        if (jobs[i].completionTick > jobs[i].deadlineTick)
        {
            deadlineMissed = true;
        }
        else {
            deadlineMissed = false;
        }

        if (deadlineMissed)
            deadLineMisses++;

        totalWaitingTicks += jobs[i].waitingTicks;


        turnaroundTicks = jobs[i].completionTick - jobs[i].arrivalTick;

        // Find the latest completion tick among completed jobs.
        if (jobs[i].completionTick != -1 &&
            jobs[i].completionTick > makespan)
        {
            makespan = jobs[i].completionTick;
        }

        output << "\nJob ID          : " << jobs[i].id << '\n';
        output << "Remaining ticks : " << jobs[i].remainingTicks << '\n';
        output << "Completion tick : " << jobs[i].completionTick << '\n';
        output << "Waiting ticks   : " << jobs[i].waitingTicks << '\n';
        output << "Turnaround ticks: " << turnaroundTicks << '\n';
        output << "Deadline status : "
            << (deadlineMissed ? "MISSED" : "MET") << '\n';
    }
    if (!jobs.empty())
    {
        averageWaitingTicks = (1.0 * totalWaitingTicks) / jobs.size();
    }

    output << "\n========== SUMMARY ==========\n";
    output << "Average waiting ticks: " << averageWaitingTicks << '\n';
    output << "Deadline misses      : " << deadLineMisses << '\n';
    output << "Makespan             : " << makespan << "\n";
    output << "Final tick           : " << tick << "\n";
    output << "Completed jobs       : " << completedJobs << '\n';
    output << "Uncompleted jobs     : " << jobs.size() - completedJobs << "\n";


    output << "\n========== WORKER RESULTS ==========";
    for (std::size_t w = 0; w < workers.size(); w++)
    {
        const Worker& worker = workers[w];

        double utilisation = 0.0;

        output << "\nWorker ID      : " << worker.id << '\n';
        output << "Busy ticks     : " << worker.busyTicks << '\n';
        output << "Available ticks: " << worker.availableTicks << '\n';

        if (worker.availableTicks > 0)
        {
            utilisation = (worker.busyTicks * 100.0) / worker.availableTicks;
        }

        output << "Utilisation    : " << utilisation << "%\n";
    }
}

// Convert policy values to readable names.
std::string policyName(SchedulingPolicy policy)
{
    switch (policy)
    {
    case SchedulingPolicy::FIFO:
        return "FIFO";

    case SchedulingPolicy::SJF:
        return "SJF";

    case SchedulingPolicy::RR:
        return "RR";

    case SchedulingPolicy::PP:
        return "PP";
    }

    throw std::invalid_argument("Unknown scheduling policy.");
}

// Convert recovery values to readable names.
std::string recoveryName(RecoveryMode recoveryMode)
{
    switch (recoveryMode)
    {
    case RecoveryMode::Resume:
        return "resume";

    case RecoveryMode::Restart:
        return "restart";
    }

    throw std::invalid_argument("Unknown recovery mode.");
}