#pragma once
#include <string>

enum class JobState{
	NotArrived,
	Ready,
	Running,
	Completed
};

struct Job {
	std::string id;
	int arrivalTick;
	int durationTicks;

	int memoryUnits;
	int priority;
	int deadlineTick;

	int remainingTicks;
	int waitingTicks = 0;
	int completionTick = -1;
	JobState state = JobState::NotArrived;

	Job(
		const std::string& jobId,
		int arrival,
		int duration,
		int memory,
		int jobPriority,
		int deadline
	) : 
		id(jobId), 
		arrivalTick(arrival), 
		durationTicks(duration), 
		memoryUnits(memory), 
		priority(jobPriority), 
		deadlineTick(deadline), 
		remainingTicks(duration)
	
	{

	}
};
