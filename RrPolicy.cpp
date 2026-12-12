#include "RrPolicy.h"

std::optional<std::size_t> selectRrJob(
	const std::vector<Job>& jobs,
	const Worker& worker,
	std::deque<std::size_t>& readyQueue
) 
{
	for (size_t i = 0; i < readyQueue.size(); i++)
	{
		if (jobs[readyQueue[i]].state == JobState::Ready && jobs[readyQueue[i]].memoryUnits <= worker.memoryCapacity) {

			std::size_t selectedIndex = readyQueue[i];
			readyQueue.erase(readyQueue.begin() + i);
			return selectedIndex;
		}
	}
	return std::nullopt;
}