#include "compiler.hpp"
#include <cstdlib>
#include <map>
#include <stack>
#include <stdexcept>
#include <string>

// Pass: scan loops, [>] / [<<] -> SCAN
std::vector<Instruction> pass_scan(const std::vector<Instruction> &in) {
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

// Pass: link brackets, set each JZ/JNZ arg to its match's index
// Brackets are already checked against the source in pass_condense so a
// mismatch here means an optimization pass broke the program
void pass_link_brackets(std::vector<Instruction> &program) {
    std::stack<size_t> brackets = {};
    for (size_t i = 0; i < program.size(); i++) {
        if (program[i].op == Opcode::JZ) {
            brackets.push(i);
        } else if (program[i].op == Opcode::JNZ) {
            if (brackets.empty()) {
                throw std::logic_error("unmatched brackets after optimization");
            }
            size_t open = brackets.top();
            brackets.pop();
            program[i].arg = static_cast<int32_t>(open);
            program[open].arg = static_cast<int32_t>(i);
        }
    }
    if (!brackets.empty()) {
        throw std::logic_error("unmatched brackets after optimization");
    }
}

// Pass: clear and multiply loops, [-] -> SET0, [->++<] -> MUL + SET0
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
            for (const auto &[target, change] : changes) {
                if (std::abs(target) > MAX_OFFSET)
                    loop = false;
            }
            // The loop counter must step by -1 or +1 (mod 256). With +1 the
            // loop runs -x times instead of x, so the factors are negated.
            uint8_t step = static_cast<uint8_t>(changes[0]);
            if (loop && offset == 0 && j < in.size() &&
                (step == 0xFF || step == 0x01)) {
                for (const auto &[target, change] : changes) {
                    if (target == 0 || change == 0)
                        continue;
                    int factor = (step == 0xFF) ? change : -change;
                    pass.push_back(Instruction{
                        Opcode::MUL, static_cast<uint8_t>(factor), 0, target});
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

// Pass: pointer offsets, fold MOVs into the offsets of later instructions
std::vector<Instruction> pass_offsets(const std::vector<Instruction> &in) {
    std::vector<Instruction> pass{};

    int running = 0;
    for (const Instruction &i : in) {
        switch (i.op) {
        case Opcode::MOV:
            running += i.arg;
            if (std::abs(running) > MAX_OFFSET) {
                pass.push_back(Instruction{Opcode::MOV, 0, 0, running});
                running = 0;
            }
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
            auto new_offset = static_cast<int16_t>(i.offset + running);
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

// Pass: condense runs, source -> instructions, merging runs of +- and <>
std::vector<Instruction> pass_condense(std::string_view in) {
    std::vector<Instruction> instructions{};

    struct Position {
        int line;
        int column;
    };
    std::stack<Position> open_brackets{};
    int line = 1;
    int column = 0;
    auto where = [](Position p) {
        return " at line " + std::to_string(p.line) + ", column " +
               std::to_string(p.column);
    };

    for (char c : in) {
        column++;
        switch (c) {
        case '\n':
            line++;
            column = 0;
            break;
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
            open_brackets.push({line, column});
            instructions.push_back(Instruction{Opcode::JZ, 0, 0, 0});
            break;
        case ']':
            if (open_brackets.empty())
                throw std::runtime_error("unmatched ']'" +
                                         where({line, column}));
            open_brackets.pop();
            instructions.push_back(Instruction{Opcode::JNZ, 0, 0, 0});
            break;
        default:
            break;
        }
    }
    if (!open_brackets.empty())
        throw std::runtime_error("unmatched '['" + where(open_brackets.top()));

    for (const Instruction &instr : instructions) {
        if (instr.op == Opcode::MOV &&
            std::abs(instr.arg) >= static_cast<int>(TAPE_SIZE))
            throw std::runtime_error("move longer than the tape");
    }

    return instructions;
}

std::vector<Instruction> compile(std::string_view in) {
    std::vector<Instruction> program = pass_condense(in);
    program = pass_scan(program);
    program = pass_clear_multiply(program);
    program = pass_offsets(program);
    pass_link_brackets(program);

    return program;
}
