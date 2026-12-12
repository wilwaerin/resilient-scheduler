# Resilient Scheduler

A deterministic **C++20** simulator for comparing scheduling policies when workers have limited memory and can fail mid-job. A single simulation loop models multiple workers, so the same inputs can be replayed without variation from operating system thread scheduling.

**[Explore 48 runs](docs/comparison.csv) · [Run locally](#build-and-run) · [Read the technical guide](docs/guide.md)**

## What happens when a worker fails?

A job can either **resume** from its last progress point or **restart** from the beginning. In the [failure recovery workload](data/assessment/05_failure_recovery), FIFO finished all 16 jobs in both modes. Restarting increased the makespan from 33 to 37 ticks and caused nine missed deadlines.

![Deadline misses for resume and restart respectively. FIFO 0 and 9, SJF 3 and 3, Round Robin 5 and 5, Priority 3 and 5.](docs/recovery.png)

| Scheduling policy | Resume / restart makespan (ticks) | Resume / restart mean wait (ticks) |
| --- | ---: | ---: |
| FIFO | 33 / 37 | 11.7500 / 15.1250 |
| Shortest Job First | 45 / 46 | 10.0625 / 10.8750 |
| Round Robin (q = 2) | 36 / 36 | 15.1250 / 15.1250 |
| Priority | 34 / 36 | 10.4375 / 11.5625 |

The policy with the shortest average wait did not finish first. With resume enabled, SJF averaged 10.0625 ticks of waiting but took 45 ticks to finish. FIFO averaged 11.75 ticks and finished in 33. The choice depends on which metric matters for a given workload.

## Experiment design

Six workloads × four policies × two recovery modes give 48 configurations. The simulator reads workers, jobs and failure events from CSV, validates memory requirements, then records per-tick transitions and final metrics. The [120-job stress workload](data/stress/01_bursts_memory_failures) combines burst arrivals, memory constraints and failures.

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

## Project credits

**Berkay Mustafaoğlu** · MSc Computer Game Engineering, Newcastle University · CSC8501

The five assessment workloads were supplied for the module. The stress workload was designed for this project. The [development disclosure](AI_USE.md) describes AI assistance, implementation decisions and verification.
