#pragma once

#include "bytecode.hpp"
#include <vector>

class CodeBuffer;

CodeBuffer jit(const std::vector<Instruction> &in);
void runJit(const std::vector<Instruction> &in);
