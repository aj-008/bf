#pragma once

#include "bytecode.hpp"
#include <vector>

void run_jit(const std::vector<Instruction> &instructions);
