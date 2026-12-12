#pragma once

#include <string>

struct FailureEvent
{
	std::string workerId;
	int startTick;
	int durationTicks;

	FailureEvent(
		const std::string& id, int start, int duration
	): workerId(id), startTick(start), durationTicks(duration)
	
	{
	
	}
};