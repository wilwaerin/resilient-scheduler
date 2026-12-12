$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$folder = Join-Path $projectRoot "data/stress/01_bursts_memory_failures"

New-Item -ItemType Directory -Path $folder -Force | Out-Null

# Different capacities; deliberately unsorted input order.
@(
    "worker_id,memory_capacity"
    "003,16"
    "001,4"
    "002,8"
) | Set-Content "$folder/workers.csv" -Encoding ASCII

$jobLines = @(
    "job_id,arrival_tick,duration_ticks,memory_units,priority,deadline_tick"
)

# Deterministic generation: 120 jobs, 12 arrivals every three ticks.
for ($i = 1; $i -le 120; $i++) {
    $jobId = "{0:D3}" -f $i
    $arrival = [int]([math]::Floor(($i - 1) / 12.0) * 3)
    $duration = 1 + (($i * 7) % 9)

    $memoryChoices = @(2, 4, 8, 16)
    $memory = $memoryChoices[($i - 1) % 4]

    # Add occasional long jobs that require the largest worker.
    if ($i % 10 -eq 0) {
        $duration = 18
        $memory = 16
    }

    $priority = 1 + (($i * 3) % 5)
    $deadline = $arrival + $duration + 12 + (($i % 4) * 4)

    $jobLines += "$jobId,$arrival,$duration,$memory,$priority,$deadline"
}

$jobLines | Set-Content "$folder/jobs.csv" -Encoding ASCII

@(
    "worker_id,start_tick,duration_ticks"
    "003,4,3"
    "002,8,2"
    "001,14,2"
    "003,22,4"
) | Set-Content "$folder/failures.csv" -Encoding ASCII

Write-Host "Stress workload created: $folder"
Write-Host "Jobs: 120 | Workers: 3 | Failure events: 4"
Write-Host "Generation is deterministic; no random seed is required."