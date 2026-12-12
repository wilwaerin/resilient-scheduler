#include "PriorityPolicy.h"

std::optional<std::size_t> selectPriorityJob(const std::vector<Job>& jobs, const Worker& worker) {

	std::optional<std::size_t> selectIndex;

	for (size_t i = 0; i < jobs.size(); i++)
	{
		if (jobs[i].state == JobState::Ready && jobs[i].memoryUnits <= worker.memoryCapacity) {

			if (!selectIndex.has_value())
			{
				selectIndex = i;
			}
			else {
				if (jobs[i].priority < jobs[selectIndex.value()].priority)
				{
					selectIndex = i;
				}
				else if (jobs[i].priority == jobs[selectIndex.value()].priority && 
					jobs[i].arrivalTick < jobs[selectIndex.value()].arrivalTick)
				{
					selectIndex = i;
				}
				else if (
					jobs[i].priority == jobs[selectIndex.value()].priority &&
					jobs[i].arrivalTick == jobs[selectIndex.value()].arrivalTick &&
					jobs[i].id < jobs[selectIndex.value()].id)
				{
					selectIndex = i;
				}
			}
			
		}
	}

	return selectIndex;
}