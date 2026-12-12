#include "FifoPolicy.h"
#include <vector>
#include <string>
#include <cstddef>
#include <optional>

std::optional<std::size_t> selectFifoJob(const std::vector<Job>& jobs, const Worker& worker) {
    std::optional<std::size_t> selectIndex;

    for (size_t i = 0; i < jobs.size(); i++)
    {
        if (jobs[i].state == JobState::Ready && jobs[i].memoryUnits <= worker.memoryCapacity) {

            if (!selectIndex.has_value()) {
                selectIndex = i;
            }
            else {
                if (jobs[i].arrivalTick < jobs[selectIndex.value()].arrivalTick ||
                    (jobs[i].arrivalTick == jobs[selectIndex.value()].arrivalTick && jobs[i].id < jobs[selectIndex.value()].id))
                {
                    selectIndex = i;
                }
            }
        }
    }


    return selectIndex;
}