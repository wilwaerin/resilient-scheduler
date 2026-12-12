# AI use declaration and review note

## Tools, timing and purposes

I used OpenAI ChatGPT during development in October 2026, including implementation, testing and review on 20–22 October. I used it to understand the coursework, learn C++ concepts, discuss scheduling rules, diagnose errors, organise files, suggest tests and help prepare documentation.

The amount of assistance changed during development. Initially, I asked the assistant to describe the required steps rather than supply complete code. I wrote early data structures and scheduling logic myself, submitted my attempts, and used feedback to correct them. Later, I also accepted complete code snippets and functions, particularly for supporting features such as CSV input, command-line options, tracing, reporting and PowerShell test/experiment scripts. I integrated these into my Visual Studio project and ran them. The final program is therefore AI-assisted; I do not claim to have independently authored every line.

ChatGPT also drafted the README, engineering report and this declaration using the shared code, discussion and recorded results. It performed additional compilation and trace checks in its own environment; these are distinguished from tests I ran locally.

## Material interaction and decision

I supplied the project archive and asked for a final review. The assistant identified that memory-feasibility checks ran before some basic value checks. For example, a job with duration zero and memory greater than every worker's capacity could be reported as an impossible workload instead of an invalid duration. It also identified missing validation for priority values below one.

I accepted the recommendation to move feasibility checking after value validation and add the priority check. This distinguishes malformed input from a valid but impossible workload. I also changed the total waiting accumulator to `long long` following the review. I retained the existing scheduling rules.

Relevant AI-generated regression-test excerpt:

```powershell
@{
    Name = "Invalid duration checked before memory feasibility"
    Jobs = @("001,0,0,9,1,10")
    Failures = @()
    Diagnostic = "duration must be greater than zero"
}
```

## Verification and limitations

I rebuilt the program and ran `tests/run_tests.ps1` locally. The original 20 checks passed; after adding zero-priority and validation-order cases, the result was 22 passed and zero failed. The suite also checks hand-calculated FIFO metrics, RR mid-quantum resume/restart behaviour, deterministic repeated outputs and unchanged results when tracing is disabled.

I ran the 48 experiment configurations and supplied their recorded results for comparison. Passing these runs does not establish correctness for every input. Remaining limitations include `int` time counters, public mutable state and static PP without ageing. PP is an established priority rule, not an invented algorithm.

## Responsibility

I have inspected and tested the submitted program and reviewed its claims. I take responsibility for the submission and can explain its operation, design decisions, results and acknowledged limitations, including the parts developed with AI assistance.
