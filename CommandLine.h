#pragma once

#include "SimulationConfig.h"

#include <ostream>

SimulationConfig parseCommandLine(int argc, char* argv[]);

void printCommandLineHelp(std::ostream& output);