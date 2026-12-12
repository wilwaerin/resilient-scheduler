# Resilient Scheduler

A deterministic, single-threaded C++20 simulator for scheduling jobs across workers with different memory capacities. It compares how scheduling decisions and worker failures affect waiting time, deadline misses and total completion time.

**Private coursework copy** · Newcastle University · CSC8501  
Keep this repository private pending permission to share assessed work and supplied datasets. See the [AI assistance declaration](AI_USE.md) for development and review details.

## What happens when a worker fails?

The simulator can either resume a job from its remaining work or restart it from the beginning. In the supplied [failure recovery scenario](data/assessment/05_failure_recovery), FIFO completed all 16 jobs in both modes, but restarting caused nine deadline misses.

| Policy | Recovery | Makespan (ticks) | Mean waiting (ticks) | Missed deadlines |
| --- | --- | ---: | ---: | ---: |
| FIFO | Resume | 33 | 11.7500 | 0 |
| FIFO | Restart | 37 | 15.1250 | 9 |
| Round Robin (q = 2) | Resume | 36 | 15.1250 | 5 |
| Round Robin (q = 2) | Restart | 36 | 15.1250 | 5 |

These results describe one workload. [Compare all 48 runs](docs/comparison.csv) across six workloads, four policies and two recovery modes.

## Build and run

Run commands from the repository root. No external C++ libraries are required.

### Visual Studio 2022

Install Desktop development with C++, the MSVC v143 toolset and a Windows SDK. Open **coursework.vcxproj**, choose **Release / x64**, set **Project Properties > Debugging > Working Directory** to **$(ProjectDir)** and run without arguments for the menu.

Alternatively, use an x64 Native Tools Command Prompt:

```bat
cl /std:c++20 /EHsc /W4 *.cpp /Fe:coursework.exe
coursework.exe --help
```

### Linux

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic *.cpp -o coursework
./coursework --workers data/assessment/05_failure_recovery/workers.csv --jobs data/assessment/05_failure_recovery/jobs.csv --failures data/assessment/05_failure_recovery/failures.csv --policy fifo --recovery resume
```

Change the final argument to `restart` to reproduce the second row above.

## Code map

- [Simulation.cpp](Simulation.cpp) advances the clock, tracks workers and handles failures.
- [FIFO](FifoPolicy.cpp), [Shortest Job First](SjfPolicy.cpp), [Round Robin](RrPolicy.cpp) and [Priority](PriorityPolicy.cpp) implement the scheduling policies. SJF and Priority are non-pre-emptive.
- [Validation.cpp](Validation.cpp) distinguishes malformed input from infeasible jobs.
- [Trace.cpp](Trace.cpp) and [Report.cpp](Report.cpp) record state transitions and metrics.

## Tests and experiments

After the command-line Windows build, run in PowerShell:

```powershell
.\tests\run_tests.ps1 -Executable .\coursework.exe
.\tests\run_experiments.ps1 -Executable .\coursework.exe
```

For a Visual Studio build, substitute the actual executable path. Generated output under `results/` is ignored by Git. See the [technical guide](docs/guide.md) for input formats, tie-breaking, recovery semantics, metrics and limitations.

This copy targets v143 instead of the submission's v145. The original C++ sources are unchanged. The submission report and raw experiment logs are omitted. The comparison table retains the measured values without local output paths.
