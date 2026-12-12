## Requirements

- A C++20 compiler and standard library.

- Windows PowerShell for the supplied automated test and experiment scripts.

- No third-party C++ libraries are required.

The Visual Studio project specifies platform toolset v143. If this toolset is

unavailable, select an installed C++20-capable toolset in Project Properties,

or use the compiler commands below.

Run commands from the project directory containing the source files,

`data/` and `tests/`. All relative paths are resolved from the current

working directory.

## Build

### Visual Studio

1. Open `coursework.vcxproj`.

2. Select Debug or Release and the x64 platform.

3. Confirm that the C++ language standard is C++20.

4. Build the project.

5. Set Debugging > Working Directory to `$(ProjectDir)`.

6. Clear Debugging > Command Arguments to use the interactive menu.

The executable location depends on the solution's output settings.

The examples below use a direct compiler build to produce

`coursework.exe` in the project directory.

### Windows: MSVC command line

Open an x64 Native Tools Command Prompt for Visual Studio, then change

to the project directory:

```bat

cl /std:c++20 /EHsc /W4 *.cpp /Fe:coursework.exe

```

The `cl` command requires the Visual Studio developer environment;

it may not be available in an ordinary PowerShell window.

### Linux: GCC

```bash

g++ -std=c++20 -Wall -Wextra -Wpedantic -O2 *.cpp -o coursework

```

On Linux, replace `.\coursework.exe` in the examples with `./coursework`.

The supplied `.ps1` scripts require PowerShell.

## Interactive mode

Run without arguments:

```powershell

.\coursework.exe

```

The menu selects:

- One of the five assessment workloads or a custom workload folder.

- FIFO, SJF, RR or PP.

- Resume or restart recovery.

- A positive quantum for RR.

- Whether to save a CSV trace.

A custom menu workload folder must contain `jobs.csv`, `workers.csv`

and `failures.csv`. A failure file with only its header represents

no failures.

## Command-line mode

Display supported options:

```powershell

.\coursework.exe --help

```

Example: FIFO with failure recovery:

```powershell

.\coursework.exe --workers data/assessment/05_failure_recovery/workers.csv --jobs data/assessment/05_failure_recovery/jobs.csv --failures data/assessment/05_failure_recovery/failures.csv --policy fifo --recovery resume

```

Example: RR with explicit output paths:

```powershell

.\coursework.exe --workers data/assessment/05_failure_recovery/workers.csv --jobs data/assessment/05_failure_recovery/jobs.csv --failures data/assessment/05_failure_recovery/failures.csv --policy round-robin --quantum 2 --recovery restart --seed 8501 --trace results/example/trace.csv --summary results/example/summary.txt

```

| Option | Meaning |

|---|---|

| `--workers FILE` | Required worker CSV |

| `--jobs FILE` | Required job CSV |

| `--failures FILE` | Optional failure CSV; omitted means no failures |

| `--policy NAME` | `fifo`, `sjf`, `round-robin`, or `priority`; default `fifo` |

| `--recovery MODE` | `resume` or `restart`; default `resume` |

| `--quantum N` | Positive RR quantum; default `2` |

| `--seed N` | Recorded unsigned integer; default `8501` |

| `--trace FILE` | Explicit CSV trace destination |

| `--no-trace` | Disable CSV trace recording |

| `--summary FILE` | Explicit text summary destination |

| `--help` | Display usage information |

Policy aliases `rr` and `pp` are also accepted.

Quote paths containing spaces. Do not combine `--trace` and `--no-trace`.

The simulator uses fixed CSV inputs and no randomness. The seed is

recorded as configuration metadata and does not change scheduling.

## Input format

Use plain, unquoted comma-separated fields with these exact headers:

Workers:

```csv

worker_id,memory_capacity

001,8

```

Jobs:

```csv

job_id,arrival_tick,duration_ticks,memory_units,priority,deadline_tick

001,0,4,4,1,10

```

Failures:

```csv

worker_id,start_tick,duration_ticks

001,1,2

```

Identifiers are strings and must be unique within jobs or workers.

Priority 1 is highest. Job duration, memory requirement and worker capacity

must be positive. Arrival ticks are non-negative.

The parser accepts LF and CRLF line endings. Quoted fields, comments,

blank records and a UTF-8 byte-order mark are not supported.

## Scheduling rules

Workers are considered in ascending identifier order. Each worker executes

at most one job per tick. A job must fit entirely within that worker's

memory capacity; memory is not pooled between workers.

- FIFO: earliest original arrival, then ascending job ID.

- SJF: shortest original duration, then arrival, then job ID.

- PP: lowest priority number, then arrival, then job ID.

- RR: first eligible job in the ready queue. An unfinished job whose

quantum expires returns to the back of the queue.

FIFO, SJF and PP do not interrupt a running job because another job arrives.

Worker failure can interrupt any policy.

For RR, jobs whose slices expire are queued at the end of execution.

At the next tick, failure-displaced jobs are appended in worker order,

followed by new arrivals ordered by arrival and ID.

Jobs that do not fit the current worker are skipped without rotating

the remaining queue.

PP is a static priority scheduling policy. Its objective is to favour

high-priority ready jobs; it does not guarantee the best overall waiting

time or deadline performance.

## Tick and recovery semantics

For each interval `[t, t + 1)`:

1. Apply worker failures and recoveries.

2. Release newly arrived jobs.

3. Assign ready jobs to available, idle workers.

4. Increment waiting time for jobs still Ready.

5. Execute one tick on each assigned, available worker.

6. Complete finished jobs at `t + 1`, or requeue expired RR slices.

A failure starting at `s` with duration `d` applies during `[s, s + d)`.

- Resume preserves the displaced job's remaining work.

- Restart resets its remaining work to its original duration.

Displaced jobs become Ready and may subsequently run on another eligible

worker.

## Assumptions and specification interpretations

- Failure intervals are half-open: a failure starting at `s` for `d` ticks applies during `[s, s + d)`. The supplied valid failure intervals do not overlap or touch.
- Identifiers are treated as non-empty strings. Published tie-breaks use ascending identifier order; for the supplied three-digit IDs, lexical and numerical order are identical.
- Worker utilisation is observed from tick 0 until makespan. Operational idle intervals count as available; failed intervals count as neither busy nor available. A zero available-tick denominator is reported as 0%.
- RR boundary order is documented explicitly because simultaneous queue events require a deterministic convention: an expired slice is appended at the end of the previous execution interval; on the next tick, failure-displaced jobs are appended in ascending worker order, then new arrivals in arrival/ID order. Memory-ineligible queue entries are skipped without rotating the queue.
- The supplied CSV workloads and the stress generator are deterministic. `--seed` is recorded as run metadata but does not alter scheduling because the simulator uses no randomness.

## Outputs and metrics

Successful runs print a report and save a text summary.

CSV tracing is enabled by default. Generated output paths are under:

```text

results/<workload-folder>/<policy>_<recovery>[_qN]_summary.txt

results/<workload-folder>/<policy>_<recovery>[_qN]_trace.csv

```

Repeating a run with the same output paths overwrites those output files.

Output paths are checked to prevent overwriting input files.

Metrics:

- Completion tick: the boundary at which the job finishes.

- Turnaround: completion tick minus arrival tick.

- Waiting: ticks spent Ready without executing.

- Makespan: the latest completed job's completion tick; zero for no jobs.

- Deadline miss: completion tick strictly greater than the deadline.

- Worker utilisation: `100 × busy_ticks / available_ticks`.

- Available ticks exclude failures but include operational idle time.

- Busy ticks include execution later discarded by restart.

- Utilisation is reported as zero when available ticks are zero.

The trace contains every job and worker at two phases:

- `scheduled`: after assignment, before execution.

- `after_execution`: at the next boundary, after completion and RR handling.

At `scheduled`, the available counter already includes the current

operational interval. At `after_execution`, failure/recovery processing

for the next interval has not yet occurred.

`--no-trace` disables the CSV file; console scheduling messages remain.

## Automated tests

After building `coursework.exe` in the project directory:

```powershell

powershell -ExecutionPolicy Bypass -File .\tests\run_tests.ps1 -Executable .\coursework.exe

```

For the development solution's executable location:

```powershell

powershell -ExecutionPolicy Bypass -File .\tests\run_tests.ps1 -Executable .\x64\Debug\coursework.exe

```

The suite contains 22 checks covering CLI errors, hand-calculated FIFO

metrics, idle intervals, repeated-run determinism, trace-enabled/disabled

equivalence, RR mid-quantum failure recovery, malformed inputs and

impossible workloads.

Expected result:

```text

Passed: 22

Failed: 0

```

The script creates its test fixtures under `tests/data/` and writes

outputs to a separate folder under `results/tests/`.

It returns a non-zero exit status if a check fails.

## Reproduce the experiments

Generate the additional stress workload:

```powershell

powershell -ExecutionPolicy Bypass -File .\tests\create_stress.ps1

```

Run the complete experiment batch:

```powershell

powershell -ExecutionPolicy Bypass -File .\tests\run_experiments.ps1 -Executable .\coursework.exe

```

The batch runs six workloads, four policies and two recovery modes:

48 runs in total. RR uses quantum 2.

The stress workload contains 120 jobs, three workers with different

capacities and four failure events. Generation is deterministic.

Each batch creates a new folder under `results/experiments/` containing

`comparison.csv` and per-run summaries, traces, console logs and JSON

configuration records. Configuration records include arguments and

SHA-256 hashes of inputs and the executable.

## Source organisation

| Component | Responsibility |

|---|---|

| `coursework.cpp` | Configuration, input/output setup and orchestration |

| `Job.h`, `Worker.h`, `FailureEvent.h` | Simulation data |

| `Simulation.cpp` | Tick processing and state transitions |

| `FifoPolicy.cpp`, `SjfPolicy.cpp`, `RrPolicy.cpp`, `PriorityPolicy.cpp` | Job selection |

| `CsvReader.cpp` | CSV parsing |

| `Validation.cpp` | Input validation and feasibility checks |

| `ConsoleMenu.cpp`, `CommandLine.cpp` | User interfaces |

| `Report.cpp` | Metrics and human-readable reports |

| `Trace.cpp` | CSV state snapshots |

## Error handling and limitations

Exit codes:

- `0`: successful run or help.

- `1`: input, configuration or runtime error.

- `2`: an impossible workload detected before execution.

If any job cannot fit on any worker, the entire workload is rejected

before execution. The console reports zero completed jobs, all jobs

uncompleted and makespan N/A. This preflight rejection does not create

summary or trace files.

Time and per-job counters use `int`; extremely large simulation horizons

are not supported reliably. Total waiting is accumulated using `long long`.

The engine is single-threaded and uses one shared implementation for all

policies. State is represented by structs and a simulation function.

PP has no ageing mechanism, so sustained higher-priority arrivals can

delay lower-priority jobs.
