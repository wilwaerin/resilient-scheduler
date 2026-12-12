#include "Simulation.h"
#include "FifoPolicy.h"
#include "SchedulingPolicy.h"
#include "SjfPolicy.h"
#include "RrPolicy.h"
#include "PriorityPolicy.h"
#include "Validation.h"
#include "Trace.h"

#include <iostream>
#include <optional>
#include <algorithm>
#include <deque>

void runSimulation(
    std::vector<Job>& jobs,
    std::vector<Worker>& workers,
    int& tick,
    std::size_t& completedJobs,
    const std::vector<FailureEvent>& failures,
    RecoveryMode recoveryMode,
    SchedulingPolicy schedulingPolicy,
    int quantumTicks,
    std::ostream* traceOutput
)
{
    validateSimulationInputs(
        jobs, workers, failures, schedulingPolicy, quantumTicks
    );
    

    std::sort(workers.begin(), workers.end(),
        [](const Worker& a, const Worker& b)
        {
            return a.id < b.id;
        });

    std::deque<std::size_t> readyQueue;

    while (completedJobs < jobs.size()) {
        
        std::vector<std::size_t> newArrivals;

        for (std::size_t w = 0; w < workers.size(); w++)
        {
            Worker& worker = workers[w];

            worker.available = true;

            for (size_t i = 0; i < failures.size(); i++)
            {
                if (worker.id == failures[i].workerId && tick >= failures[i].startTick && tick < failures[i].startTick + failures[i].durationTicks)
                    worker.available = false;
            }

            if (!worker.available && worker.currentJobIndex.has_value())
            {
                jobs[worker.currentJobIndex.value()].state = JobState::Ready;

                if (recoveryMode == RecoveryMode::Restart)
                {
                    jobs[worker.currentJobIndex.value()].remainingTicks = jobs[worker.currentJobIndex.value()].durationTicks;
                }

                if (schedulingPolicy == SchedulingPolicy::RR)
                {
                    readyQueue.push_back(worker.currentJobIndex.value());
                }

                worker.currentJobIndex.reset();

                worker.sliceTicks = 0;
            }
        }

        for (size_t i = 0; i < jobs.size(); i++)
        {
            if (jobs[i].state == JobState::NotArrived && jobs[i].arrivalTick <= tick) {

                jobs[i].state = JobState::Ready;

                if (schedulingPolicy == SchedulingPolicy::RR)
                {
                    newArrivals.push_back(i);
                }
            }
        }

        std::sort(newArrivals.begin(), newArrivals.end(),
            [&jobs](std::size_t a, std::size_t b)
            {
                if (jobs[a].arrivalTick != jobs[b].arrivalTick) {
                    return jobs[a].arrivalTick < jobs[b].arrivalTick;
                }
                else
                {
                    return jobs[a].id < jobs[b].id;
                }
            });

        for (std::size_t i = 0; i < newArrivals.size(); i++)
        {
            readyQueue.push_back(newArrivals[i]);
        }

        for (std::size_t w = 0; w < workers.size(); w++)
        {
            Worker& worker = workers[w];

            if (worker.available)
            {
                worker.availableTicks++;
            }

            if (worker.available == true && !worker.currentJobIndex.has_value())
            {
                std::optional<std::size_t> selectIndex;

                if (schedulingPolicy == SchedulingPolicy::FIFO) {
                    selectIndex = selectFifoJob(jobs, worker);
                }
                else if (schedulingPolicy == SchedulingPolicy::SJF) {
                    selectIndex = selectSjfJob(jobs, worker);
                }
                else if (schedulingPolicy == SchedulingPolicy::RR) {
                    selectIndex = selectRrJob(jobs, worker, readyQueue);
                }
                else if (schedulingPolicy == SchedulingPolicy::PP) {
                    selectIndex = selectPriorityJob(jobs, worker);
                }


                if (selectIndex.has_value() == true) {
                    std::cout << "[Tick " << tick << "] "
                        << "Worker: " << worker.id << " Assigned Job: "
                        << jobs[selectIndex.value()].id << '\n';

                    worker.currentJobIndex = selectIndex.value();
                    worker.sliceTicks = 0;
                    jobs[selectIndex.value()].state = JobState::Running;
                }
                else
                {
                    std::cout << "[Tick " << tick << "] "
                        << worker.id << " idle: no eligible job\n";
                }
            }
        }
        
        // Record assignments before executing this tick.
        if (traceOutput != nullptr)
        {
            writeTraceSnapshot(
                *traceOutput,
                tick,
                "scheduled",
                jobs,
                workers);
        }

        for (size_t i = 0; i < jobs.size(); i++)
        {
            if (jobs[i].state == JobState::Ready) {
                jobs[i].waitingTicks++;
            }
        }

        for (std::size_t w = 0; w < workers.size(); w++)
        {
            Worker& worker = workers[w];

            if (worker.currentJobIndex.has_value() && worker.available)
            {
                jobs[worker.currentJobIndex.value()].remainingTicks--;
                worker.busyTicks++;
                worker.sliceTicks++;

                if (jobs[worker.currentJobIndex.value()].remainingTicks == 0) {

                    jobs[worker.currentJobIndex.value()].state = JobState::Completed;
                    jobs[worker.currentJobIndex.value()].completionTick = tick + 1;
                    completedJobs++;

                    worker.currentJobIndex.reset();
                    worker.sliceTicks = 0;
                }
                else if (schedulingPolicy == SchedulingPolicy::RR && worker.sliceTicks >= quantumTicks) {

                    jobs[worker.currentJobIndex.value()].state = JobState::Ready;
                    readyQueue.push_back(worker.currentJobIndex.value());
                    worker.currentJobIndex.reset();
                    worker.sliceTicks = 0;

                }
            }
        }

        // Record results after execution and job transitions.
        if (traceOutput != nullptr)
        {
            writeTraceSnapshot(
                *traceOutput,
                tick + 1,
                "after_execution",
                jobs,
                workers);
        }


        tick++;
    }
}