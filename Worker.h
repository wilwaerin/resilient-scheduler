#pragma once
#include <string>
#include <optional>
#include <cstddef>

struct Worker
{
	std::string id;
	int memoryCapacity;
	bool available = true;

	int busyTicks = 0;
	int availableTicks = 0;
	int sliceTicks = 0;

	std::optional<std::size_t> currentJobIndex;

	Worker(
		const std::string& workerId,
		int capacity
	) : id(workerId), 
		memoryCapacity(capacity)

	{

	}
};