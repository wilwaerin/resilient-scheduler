param(
    [Parameter(Mandatory = $true)]
    [string]$Executable
)

$ErrorActionPreference = "Stop"

$exePath = (Resolve-Path -LiteralPath $Executable).Path
$exeHash = (Get-FileHash -LiteralPath $exePath -Algorithm SHA256).Hash
$projectRoot = Split-Path -Parent $PSScriptRoot

function Get-SummaryValue {
    param(
        [string]$Report,
        [string]$Label
    )

    $pattern = "(?m)^" + [regex]::Escape($Label) +
        "\s*:\s*([^\r\n]+)"

    $match = [regex]::Match($Report, $pattern)

    if (-not $match.Success) {
        throw "Missing summary field: $Label"
    }

    return $match.Groups[1].Value.Trim()
}

$workloads = @(
    "data/assessment/01_arrival_bursts"
    "data/assessment/02_mixed_durations"
    "data/assessment/03_memory_pressure"
    "data/assessment/04_deadlines_priorities"
    "data/assessment/05_failure_recovery"
    "data/stress/01_bursts_memory_failures"
)

$policies = @("fifo", "sjf", "round-robin", "priority")
$recoveryModes = @("resume", "restart")
$rows = @()

Push-Location $projectRoot

try {
    # Keep each experiment batch separate from older results.
    $batchId = [guid]::NewGuid().ToString("N")
    $batchFolder = "results/experiments/$batchId"

    New-Item -ItemType Directory -Path $batchFolder -Force |
        Out-Null

    $runNumber = 0

    foreach ($workload in $workloads) {
        $jobsPath = "$workload/jobs.csv"
        $workersPath = "$workload/workers.csv"
        $failuresPath = "$workload/failures.csv"

        $expectedJobs = @(Import-Csv -LiteralPath $jobsPath).Count

        $inputHashes = @{
            Jobs = (Get-FileHash $jobsPath -Algorithm SHA256).Hash
            Workers = (Get-FileHash $workersPath -Algorithm SHA256).Hash
            Failures = (Get-FileHash $failuresPath -Algorithm SHA256).Hash
        }

        $workloadName = Split-Path $workload -Leaf
        $workloadOutput = "$batchFolder/$workloadName"

        New-Item -ItemType Directory -Path $workloadOutput -Force |
            Out-Null

        foreach ($policy in $policies) {
            foreach ($recovery in $recoveryModes) {
                $runNumber++
                $runName = "${policy}_${recovery}"

                if ($policy -eq "round-robin") {
                    $runName += "_q2"
                }

                $summaryPath = "$workloadOutput/${runName}_summary.txt"
                $tracePath = "$workloadOutput/${runName}_trace.csv"
                $consolePath = "$workloadOutput/${runName}_console.txt"
                $configPath = "$workloadOutput/${runName}_config.json"

                $options = @(
                    "--workers", $workersPath
                    "--jobs", $jobsPath
                    "--failures", $failuresPath
                    "--policy", $policy
                    "--recovery", $recovery
                    "--seed", "8501"
                    "--trace", $tracePath
                    "--summary", $summaryPath
                )

                if ($policy -eq "round-robin") {
                    $options += @("--quantum", "2")
                }

                # Save exact arguments and input identities.
                @{
                    Workload = $workload
                    Policy = $policy
                    Recovery = $recovery
                    Seed = 8501
                    Arguments = $options
                    InputSHA256 = $inputHashes
                    ExecutableSHA256 = $exeHash
                } |
                    ConvertTo-Json -Depth 5 |
                    Set-Content -LiteralPath $configPath -Encoding UTF8

                # Keep detailed console output out of the batch display.
                $previousPreference = $ErrorActionPreference

                try {
                    $ErrorActionPreference = "Continue"
                    & $exePath @options *> $consolePath
                    $processExitCode = $LASTEXITCODE
                }
                finally {
                    $ErrorActionPreference = $previousPreference
                }

                if ($processExitCode -ne 0) {
                    throw "Run failed: $workloadName / $runName. See $consolePath"
                }

                if (-not (Test-Path -LiteralPath $tracePath)) {
                    throw "Missing trace: $tracePath"
                }

                $report = Get-Content -LiteralPath $summaryPath -Raw

                $completed = [int](Get-SummaryValue $report "Completed jobs")
                $uncompleted = [int](Get-SummaryValue $report "Uncompleted jobs")

                if ($completed -ne $expectedJobs -or $uncompleted -ne 0) {
                    throw "Not all jobs completed: $workloadName / $runName"
                }

                # Calculate the exact mean from per-job waiting values.
                $waitingMatches = [regex]::Matches(
                    $report,
                    "(?m)^Waiting ticks\s*:\s*(\d+)\s*$"
                )

                if ($waitingMatches.Count -ne $expectedJobs) {
                    throw "Missing per-job waiting values: $summaryPath"
                }

                $totalWaiting = 0L

                foreach ($waitingMatch in $waitingMatches) {
                    $totalWaiting += [long]$waitingMatch.Groups[1].Value
                }

                $averageWaiting = (
                    [double]$totalWaiting / $expectedJobs
                ).ToString(
                    "F4",
                    [System.Globalization.CultureInfo]::InvariantCulture
                )

                $rows += [pscustomobject]@{
                    Workload = $workload
                    Policy = $policy
                    Recovery = $recovery
                    Quantum = $(if ($policy -eq "round-robin") { "2" } else { "" })
                    Seed = 8501
                    Completed = $completed
                    Uncompleted = $uncompleted
                    Makespan = [int](Get-SummaryValue $report "Makespan")
                    AverageWaiting = $averageWaiting
                    DeadlineMisses = [int](Get-SummaryValue $report "Deadline misses")
                    SummaryFile = $summaryPath
                    TraceFile = $tracePath
                    ConfigurationFile = $configPath
                }

                # Preserve completed measurements even if a later run fails.
                $rows | Export-Csv `
                    -LiteralPath "$batchFolder/comparison.csv" `
                    -NoTypeInformation -Encoding UTF8

                Write-Host "[$runNumber/48] OK: $workloadName / $runName"
            }
        }
    }

    Write-Host ""
    Write-Host "Completed runs: $runNumber"
    Write-Host "Comparison table: $batchFolder/comparison.csv"
}
finally {
    Pop-Location
}