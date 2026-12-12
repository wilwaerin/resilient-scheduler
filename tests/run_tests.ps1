param(
    [Parameter(Mandatory = $true)]
    [string]$Executable
)

$ErrorActionPreference = "Stop"

# Resolve the executable before changing the working directory.
$script:exePath = (Resolve-Path -LiteralPath $Executable).Path
$projectRoot = Split-Path -Parent $PSScriptRoot

$script:passed = 0
$script:failed = 0

function Assert-True {
    param(
        [bool]$Condition,
        [string]$Message
    )

    if (-not $Condition) {
        throw $Message
    }
}

function Invoke-Scheduler {
    param([string[]]$Options)

    # Capture expected error messages without aborting the test harness.
    $previousPreference = $ErrorActionPreference

    try {
        $ErrorActionPreference = "Continue"
        $consoleLines = @(& $script:exePath @Options 2>&1)
        $processExitCode = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $previousPreference
    }

    return [pscustomobject]@{
        ExitCode = $processExitCode
        Text = ($consoleLines | ForEach-Object { "$_" }) -join "`n"
    }
}

function Run-Test {
    param(
        [string]$Name,
        [scriptblock]$Action
    )

    try {
        & $Action
        $script:passed++
        Write-Host "PASS: $Name" -ForegroundColor Green
    }
    catch {
        $script:failed++
        Write-Host "FAIL: $Name - $($_.Exception.Message)" `
            -ForegroundColor Red
    }
}

function Assert-Metric {
    param(
        [string]$Report,
        [string]$Label,
        [string]$Expected
    )

    $pattern = "(?m)^" + [regex]::Escape($Label) +
        "\s*:\s*" + [regex]::Escape($Expected) + "\s*$"

    Assert-True ($Report -match $pattern) `
        "Expected '$Label : $Expected'."
}

Push-Location $projectRoot

try {
    # Use a fresh output folder so old results cannot satisfy a test.
    $runId = [guid]::NewGuid().ToString("N")
    $outputFolder = "results/tests/$runId"

    New-Item -ItemType Directory -Path $outputFolder -Force |
        Out-Null

    # Small hand-calculated FIFO case:
    # 001 executes [0,2), worker is idle [2,3),
    # 002 executes [3,4).
    # Completion at a deadline is MET; completion after it is MISSED.
    $fixtureFolder = Join-Path $PSScriptRoot "data/tiny_fifo"

    New-Item -ItemType Directory -Path $fixtureFolder -Force |
        Out-Null

    @(
        "worker_id,memory_capacity"
        "001,8"
    ) | Set-Content "$fixtureFolder/workers.csv" -Encoding ASCII

    @(
        "job_id,arrival_tick,duration_ticks,memory_units,priority,deadline_tick"
        "001,0,2,4,1,2"
        "002,3,1,4,1,3"
    ) | Set-Content "$fixtureFolder/jobs.csv" -Encoding ASCII

    @(
        "worker_id,start_tick,duration_ticks"
    ) | Set-Content "$fixtureFolder/failures.csv" -Encoding ASCII

    $baseOptions = @(
        "--workers", "$fixtureFolder/workers.csv"
        "--jobs", "$fixtureFolder/jobs.csv"
        "--failures", "$fixtureFolder/failures.csv"
        "--policy", "fifo"
        "--recovery", "resume"
        "--seed", "8501"
    )

    $summaryPath = "$outputFolder/summary.txt"
    $tracePath = "$outputFolder/trace.csv"

    $traceOptions = $baseOptions + @(
        "--summary", $summaryPath
        "--trace", $tracePath
    )

    Run-Test "Help works without input files" {
        $result = Invoke-Scheduler -Options @("--help")

        Assert-True ($result.ExitCode -eq 0) `
            "Help returned a non-zero exit code."

        Assert-True ($result.Text.Contains("--workers")) `
            "Help did not describe --workers."
    }

    $invalidCases = @(
        @{
            Name = "Unknown policy is rejected"
            Options = @("--policy", "banana")
            Message = "Unknown policy"
        }
        @{
            Name = "Zero quantum is rejected"
            Options = @("--quantum", "0")
            Message = "--quantum"
        }
        @{
            Name = "Negative quantum is rejected"
            Options = @("--quantum", "-1")
            Message = "--quantum"
        }
        @{
            Name = "Negative seed is rejected"
            Options = @("--seed", "-1")
            Message = "--seed"
        }
        @{
            Name = "Missing option value is rejected"
            Options = @("--workers")
            Message = "Missing value"
        }
        @{
            Name = "Unknown option is rejected"
            Options = @("--banana")
            Message = "Unknown command-line option"
        }
    )

    foreach ($case in $invalidCases) {
        Run-Test $case.Name {
            $result = Invoke-Scheduler -Options $case.Options

            Assert-True ($result.ExitCode -ne 0) `
                "Invalid input returned success."

            Assert-True ($result.Text.Contains($case.Message)) `
                "Expected diagnostic was missing."
        }
    }

    Run-Test "Hand-calculated FIFO metrics" {
        $result = Invoke-Scheduler -Options $traceOptions

        Assert-True ($result.ExitCode -eq 0) `
            "The valid FIFO run failed."

        $report = Get-Content -LiteralPath $summaryPath -Raw

        Assert-Metric $report "Makespan" "4"
        Assert-Metric $report "Completed jobs" "2"
        Assert-Metric $report "Uncompleted jobs" "0"
        Assert-Metric $report "Average waiting ticks" "0.00"
        Assert-Metric $report "Deadline misses" "1"
        Assert-Metric $report "Busy ticks" "3"
        Assert-Metric $report "Available ticks" "4"
        Assert-Metric $report "Utilisation" "75.00%"
    }

    Run-Test "Trace shows execution and the idle interval" {
        $records = @(Import-Csv -LiteralPath $tracePath)

        $scheduledWorkers = @(
            $records | Where-Object {
                $_.entity -eq "worker" -and
                $_.phase -eq "scheduled"
            }
        )

        Assert-True ($scheduledWorkers.Count -eq 4) `
            "Expected one worker record for each of four intervals."

        $expectedStates = @("Busy", "Busy", "Idle", "Busy")

        for ($i = 0; $i -lt 4; $i++) {
            Assert-True (
                $scheduledWorkers[$i].tick -eq "$i" -and
                $scheduledWorkers[$i].state -eq $expectedStates[$i]
            ) "Unexpected worker state at tick $i."
        }
    }

    Run-Test "Repeated runs produce identical trace and summary" {
        $firstTraceHash =
            (Get-FileHash -LiteralPath $tracePath -Algorithm SHA256).Hash

        $firstSummaryHash =
            (Get-FileHash -LiteralPath $summaryPath -Algorithm SHA256).Hash

        $result = Invoke-Scheduler -Options $traceOptions

        Assert-True ($result.ExitCode -eq 0) `
            "The repeated run failed."

        Assert-True (
            $firstTraceHash -eq
            (Get-FileHash -LiteralPath $tracePath -Algorithm SHA256).Hash
        ) "Trace changed between identical runs."

        Assert-True (
            $firstSummaryHash -eq
            (Get-FileHash -LiteralPath $summaryPath -Algorithm SHA256).Hash
        ) "Summary changed between identical runs."
    }

    Run-Test "Disabling tracing preserves all report metrics" {
        $noTraceSummary = "$outputFolder/no_trace_summary.txt"

        $options = $baseOptions + @(
            "--no-trace"
            "--summary", $noTraceSummary
        )

        $result = Invoke-Scheduler -Options $options

        Assert-True ($result.ExitCode -eq 0) `
            "The no-trace run failed."

        Assert-True ($result.Text.Contains("Trace recording disabled.")) `
            "Tracing was not reported as disabled."

        $withTrace = Get-Content -LiteralPath $summaryPath -Raw
        $withoutTrace = Get-Content -LiteralPath $noTraceSummary -Raw

        # Configuration differs, but the entire results section must match.
        $marker = "========== JOB RESULTS =========="

        $firstPosition = $withTrace.IndexOf($marker)
        $secondPosition = $withoutTrace.IndexOf($marker)

        Assert-True (
            $firstPosition -ge 0 -and $secondPosition -ge 0
        ) "A results section was missing."

        Assert-True (
            $withTrace.Substring($firstPosition) -eq
            $withoutTrace.Substring($secondPosition)
        ) "Metrics changed when tracing was disabled."
    }

	    # RR failure case:
    # One job requires four execution ticks.
    # The worker fails during [1,3), halfway through quantum 2.
    #
    # Resume:  1 execution + 2 waiting + 3 execution = completion 6.
    # Restart: 1 lost execution + 2 waiting + 4 execution = completion 7.
    $rrFolder = Join-Path $PSScriptRoot "data/rr_mid_quantum_failure"

    New-Item -ItemType Directory -Path $rrFolder -Force |
        Out-Null

    @(
        "worker_id,memory_capacity"
        "001,8"
    ) | Set-Content "$rrFolder/workers.csv" -Encoding ASCII

    @(
        "job_id,arrival_tick,duration_ticks,memory_units,priority,deadline_tick"
        "001,0,4,4,1,6"
    ) | Set-Content "$rrFolder/jobs.csv" -Encoding ASCII

    @(
        "worker_id,start_tick,duration_ticks"
        "001,1,2"
    ) | Set-Content "$rrFolder/failures.csv" -Encoding ASCII

    $recoveryCases = @(
        @{
            Mode = "resume"
            Completion = "6"
            Busy = "4"
            Available = "4"
            Misses = "0"
            RemainingAtRecovery = "3"
        }
        @{
            Mode = "restart"
            Completion = "7"
            Busy = "5"
            Available = "5"
            Misses = "1"
            RemainingAtRecovery = "4"
        }
    )

    foreach ($recoveryCase in $recoveryCases) {
        $mode = $recoveryCase.Mode

        Run-Test "RR quantum 2 with mid-quantum failure: $mode" {
            $rrSummary = "$outputFolder/rr_${mode}_summary.txt"
            $rrTrace = "$outputFolder/rr_${mode}_trace.csv"

            $options = @(
                "--workers", "$rrFolder/workers.csv"
                "--jobs", "$rrFolder/jobs.csv"
                "--failures", "$rrFolder/failures.csv"
                "--policy", "round-robin"
                "--quantum", "2"
                "--recovery", $mode
                "--summary", $rrSummary
                "--trace", $rrTrace
            )

            $result = Invoke-Scheduler -Options $options

            Assert-True ($result.ExitCode -eq 0) `
                "The RR $mode run failed."

            $report = Get-Content -LiteralPath $rrSummary -Raw

            Assert-Metric $report "Makespan" $recoveryCase.Completion
            Assert-Metric $report "Completion tick" $recoveryCase.Completion
            Assert-Metric $report "Completed jobs" "1"
            Assert-Metric $report "Uncompleted jobs" "0"
            Assert-Metric $report "Waiting ticks" "2"
            Assert-Metric $report "Deadline misses" $recoveryCase.Misses
            Assert-Metric $report "Busy ticks" $recoveryCase.Busy
            Assert-Metric $report "Available ticks" $recoveryCase.Available
            Assert-Metric $report "Utilisation" "100.00%"

            $records = @(Import-Csv -LiteralPath $rrTrace)

            # Failed intervals must contribute neither busy nor available ticks.
            $failedWorkers = @(
                $records | Where-Object {
                    $_.entity -eq "worker" -and
                    $_.phase -eq "scheduled" -and
                    ($_.tick -eq "1" -or $_.tick -eq "2")
                }
            )

            Assert-True ($failedWorkers.Count -eq 2) `
                "Expected two failed worker intervals."

            foreach ($workerRecord in $failedWorkers) {
                Assert-True (
                    $workerRecord.state -eq "Failed" -and
                    $workerRecord.busy_ticks -eq "1" -and
                    $workerRecord.available_ticks -eq "1"
                ) "Worker counters changed during failure."
            }

            # Check whether progress was retained or reset.
            $recoveredJob = @(
                $records | Where-Object {
                    $_.entity -eq "job" -and
                    $_.id -eq "001" -and
                    $_.phase -eq "scheduled" -and
                    $_.tick -eq "3"
                }
            )

            Assert-True ($recoveredJob.Count -eq 1) `
                "Missing job snapshot at recovery."

            Assert-True (
                $recoveredJob[0].state -eq "Running" -and
                $recoveredJob[0].remaining_ticks -eq
                    $recoveryCase.RemainingAtRecovery
            ) "Incorrect remaining work after $mode recovery."
        }
    }

    # Malformed workloads must fail before producing result files.
    $jobHeader =
        "job_id,arrival_tick,duration_ticks,memory_units,priority,deadline_tick"

    $invalidWorkloads = @(

        @{
            Name = "Zero job priority"
            Jobs = @("001,0,2,4,0,10")
            Failures = @()
            Diagnostic = "priority must be at least 1"
        }
        @{
            Name = "Invalid duration checked before memory feasibility"
            Jobs = @("001,0,0,9,1,10")
            Failures = @()
            Diagnostic = "duration must be greater than zero"
        }
        @{
            Name = "Zero job duration"
            Jobs = @("001,0,0,4,1,10")
            Failures = @()
            Diagnostic = "duration"
        }
        @{
            Name = "Negative job duration"
            Jobs = @("001,0,-2,4,1,10")
            Failures = @()
            Diagnostic = "duration"
        }
        @{
            Name = "Non-integer job duration"
            Jobs = @("001,0,two,4,1,10")
            Failures = @()
            Diagnostic = "invalid duration ticks"
        }
        @{
            Name = "Missing job field"
            Jobs = @("001,0,2,4,1")
            Failures = @()
            Diagnostic = "expected six fields"
        }
        @{
            Name = "Duplicate job ID"
            Jobs = @(
                "001,0,2,4,1,10"
                "001,1,1,4,1,10"
            )
            Failures = @()
            Diagnostic = "duplicate|unique"
        }
        @{
            Name = "Unknown worker in failure schedule"
            Jobs = @("001,0,2,4,1,10")
            Failures = @("999,1,2")
            Diagnostic = "999"
        }
    )

    $caseNumber = 0

    foreach ($invalidWorkload in $invalidWorkloads) {
        $caseNumber++

        $invalidFolder =
            Join-Path $PSScriptRoot "data/invalid_$caseNumber"

        New-Item -ItemType Directory -Path $invalidFolder -Force |
            Out-Null

        @(
            "worker_id,memory_capacity"
            "001,8"
        ) | Set-Content "$invalidFolder/workers.csv" -Encoding ASCII

        (@($jobHeader) + $invalidWorkload.Jobs) |
            Set-Content "$invalidFolder/jobs.csv" -Encoding ASCII

        (@("worker_id,start_tick,duration_ticks") +
            $invalidWorkload.Failures) |
            Set-Content "$invalidFolder/failures.csv" -Encoding ASCII

        Run-Test "Reject malformed CSV: $($invalidWorkload.Name)" {
            $invalidSummary =
                "$outputFolder/invalid_${caseNumber}_summary.txt"

            $invalidTrace =
                "$outputFolder/invalid_${caseNumber}_trace.csv"

            $options = @(
                "--workers", "$invalidFolder/workers.csv"
                "--jobs", "$invalidFolder/jobs.csv"
                "--failures", "$invalidFolder/failures.csv"
                "--policy", "fifo"
                "--summary", $invalidSummary
                "--trace", $invalidTrace
            )

            $result = Invoke-Scheduler -Options $options

            Assert-True ($result.ExitCode -ne 0) `
                "Malformed workload returned success."

            Assert-True (
                $result.Text -match $invalidWorkload.Diagnostic
            ) "Expected diagnostic was missing. Actual: $($result.Text)"

            Assert-True (
                -not (Test-Path -LiteralPath $invalidSummary)
            ) "A summary was created for rejected input."

            Assert-True (
                -not (Test-Path -LiteralPath $invalidTrace)
            ) "A trace was created for rejected input."
        }
    }

    $impossibleFolder = Join-Path $PSScriptRoot "data/impossible"

    New-Item -ItemType Directory -Path $impossibleFolder -Force |
        Out-Null

    @(
        "worker_id,memory_capacity"
        "001,8"
    ) | Set-Content "$impossibleFolder/workers.csv" -Encoding ASCII

    @(
        "job_id,arrival_tick,duration_ticks,memory_units,priority,deadline_tick"
        "001,0,2,9,1,10"
    ) | Set-Content "$impossibleFolder/jobs.csv" -Encoding ASCII

    Run-Test "Impossible workload terminates with explicit counts" {
        $options = @(
            "--workers", "$impossibleFolder/workers.csv"
            "--jobs", "$impossibleFolder/jobs.csv"
            "--policy", "fifo"
            "--no-trace"
        )

        $result = Invoke-Scheduler -Options $options

        Assert-True ($result.ExitCode -eq 2) `
            "Expected exit code 2 for an impossible workload."

        Assert-Metric $result.Text "Status" "IMPOSSIBLE"
        Assert-Metric $result.Text "Completed jobs" "0"
        Assert-Metric $result.Text "Uncompleted jobs" "1"

        Assert-True ($result.Text.Contains("001")) `
            "The diagnostic did not identify the impossible job."
    }

    Write-Host ""
    Write-Host "Passed: $script:passed"
    Write-Host "Failed: $script:failed"
    Write-Host "Test outputs: $outputFolder"
}
finally {
    Pop-Location
}

if ($script:failed -gt 0) {
    exit 1
}

exit 0