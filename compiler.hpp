#pragma once

#include "bytecode.hpp"
#include <string>
#include <vector>

std::vector<Instruction> pass_condense(std::string_view in);
std::vector<Instruction> pass_clear_loops(const std::vector<Instruction> &in);
void pass_link_brackets(std::vector<Instruction> &program);
std::vector<Instruction>
pass_clear_multiply(const std::vector<Instruction> &in);
std::vector<Instruction> pass_offsets(const std::vector<Instruction> &in);

std::vector<Instruction> compile(std::string_view in);
