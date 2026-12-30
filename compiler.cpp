#include "compiler.hpp"
#include <iostream>
#include <map>
#include <stack>

std::vector<Instruction> pass_clear_loops(const std::vector<Instruction> &in) {
    std::vector<Instruction> pass;
    size_t i = 0;
    while (i < in.size()) {
        if (i + 2 < in.size() && in[i].op == Opcode::JZ &&
            in[i + 1].op == Opcode::MOV && in[i + 2].op == Opcode::JNZ) {
            pass.push_back(Instruction{Opcode::SCAN, 0, 0, in[i + 1].arg});
            i += 3;
        } else {
            pass.push_back(in[i]);
            i++;
        }
    }
    return pass;
}

void pass_link_brackets(std::vector<Instruction> &program) {
    std::stack<int> brackets = {};
    for (size_t i = 0; i < program.size(); i++) {
        if (program[i].op == Opcode::JZ) {
            brackets.push(i);
        } else if (program[i].op == Opcode::JNZ) {
            if (brackets.empty()) {
                throw std::runtime_error("unmatched brackets");
            }
            int open = brackets.top();
            brackets.pop();
            program[i].arg = open;
            program[open].arg = i;
        }
    }
    if (!brackets.empty()) {
        throw std::runtime_error("unmatched brackets");
    }
}

std::vector<Instruction>
pass_clear_multiply(const std::vector<Instruction> &in) {
    std::vector<Instruction> pass{};
    size_t i = 0;
    while (i < in.size()) {
        if (in[i].op == Opcode::JZ) {
            std::map<int, int> changes{};
            size_t j = i + 1;
            bool loop = true;
            int offset = 0;

            while (loop && j < in.size() && in[j].op != Opcode::JNZ) {
                const Instruction &inst = in[j];
                switch (inst.op) {
                case Opcode::MOV:
                    offset += inst.arg;
                    break;
                case Opcode::ADD:
                    changes[offset] += inst.arg;
                    break;
                default:
                    loop = false;
                    break;
                }
                j++;
            }
            if (loop && offset == 0 && j < in.size() && changes[0] == -1) {
                for (std::pair<int, int> c : changes) {
                    if (c.first == 0 || c.second == 0)
                        continue;
                    pass.push_back(
                        Instruction{Opcode::MUL, static_cast<uint8_t>(c.second),
                                    0, static_cast<int16_t>(c.first)});
                }
                pass.push_back(Instruction{Opcode::SET0, 0, 0, 0});
                i = j + 1;
                continue;
            }
        }
        pass.push_back(in[i]);
        i++;
    }
    return pass;
}

std::vector<Instruction> pass_offsets(const std::vector<Instruction> &in) {
    std::vector<Instruction> pass{};

    int running = 0;
    for (const Instruction &i : in) {
        switch (i.op) {
        case Opcode::MOV:
            running += i.arg;
            break;
        case Opcode::ADD:
        case Opcode::SET0:
        case Opcode::IN:
        case Opcode::OUT:
            pass.push_back(Instruction{i.op, i.factor,
                                       static_cast<int16_t>(running), i.arg});
            break;
        case Opcode::JZ:
        case Opcode::JNZ:
        case Opcode::SCAN:
            if (running != 0) {
                pass.push_back(Instruction{Opcode::MOV, 0, 0, running});
                running = 0;
            }
            pass.push_back(i);
            break;
        case Opcode::MUL: {
            int16_t new_offset = i.offset + running;
            int32_t new_arg = i.arg + running;
            pass.push_back(Instruction{i.op, i.factor, new_offset, new_arg});
            break;
        }
        case Opcode::NOP:
            break;
        }
    }

    return pass;
}

std::vector<Instruction> pass_condense(std::string_view in) {
    std::vector<Instruction> instructions{};

    for (char c : in) {
        switch (c) {
        case '>':
        case '<': {
            int delta = (c == '>') ? 1 : -1;
            if (!instructions.empty() &&
                instructions.back().op == Opcode::MOV) {
                instructions.back().arg += delta;
            } else {
                instructions.push_back(Instruction{Opcode::MOV, 0, 0, delta});
            }
            break;
        }
        case '+':
        case '-': {
            int delta = (c == '+') ? 1 : -1;
            if (!instructions.empty() &&
                instructions.back().op == Opcode::ADD) {
                instructions.back().arg += delta;
            } else {
                instructions.push_back(Instruction{Opcode::ADD, 0, 0, delta});
            }
            break;
        }
        case '.':
            instructions.push_back(Instruction{Opcode::OUT, 0, 0, 0});
            break;
        case ',':
            instructions.push_back(Instruction{Opcode::IN, 0, 0, 0});
            break;
        case '[':
            instructions.push_back(Instruction{Opcode::JZ, 0, 0, 0});
            break;
        case ']': {
            instructions.push_back(Instruction{Opcode::JNZ, 0, 0, 0});
            break;
        }
        default:
            break;
        }
    }

    return instructions;
}

std::vector<Instruction> compile(std::string_view in) {
    std::vector<Instruction> program = pass_condense(in);
    program = pass_clear_loops(program);
    program = pass_clear_multiply(program);
    program = pass_offsets(program);
    pass_link_brackets(program);

    return program;
}
