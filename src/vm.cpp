#include "vm.hpp"
#include <iostream>
#include <stdexcept>
#include <unistd.h>

// Build with -DBENCHMARK to count executed instructions.
#ifdef BENCHMARK
#include <map>
#include <string>
#endif

namespace {

#ifdef BENCHMARK
uint64_t instr_num = 0;
std::map<Opcode, uint64_t> counts{};

std::string opcode_name(Opcode op) {
    switch (op) {
    case Opcode::NOP:
        return "NOP";
    case Opcode::MOV:
        return "MOV";
    case Opcode::ADD:
        return "ADD";
    case Opcode::IN:
        return "IN";
    case Opcode::OUT:
        return "OUT";
    case Opcode::JZ:
        return "JZ";
    case Opcode::JNZ:
        return "JNZ";
    case Opcode::SET0:
        return "SET0";
    case Opcode::SCAN:
        return "SCAN";
    case Opcode::MUL:
        return "MUL";
    }
    return "";
}
#endif

void check_bounds(int dest) {
    if (dest < 0 || dest >= static_cast<int>(TAPE_SIZE))
        throw std::runtime_error("out of bounds access");
}

// Reads one byte from stdin
// EOF or an error gives 0
uint8_t read_char() {
    uint8_t c = 0;
    if (read(STDIN_FILENO, &c, 1) != 1)
        return 0;
    return c;
}

} // namespace

void run_vm(const std::vector<Instruction> &instructions) {
    std::vector<uint8_t> mem(TAPE_SIZE);
    int pointer = 0;

    for (size_t ip = 0; ip < instructions.size(); ip++) {
        Instruction i = instructions[ip];
        int dest = pointer;
        switch (i.op) {
        case Opcode::MOV:
            dest += i.arg;
            check_bounds(dest);
            pointer = dest;
            break;
        case Opcode::ADD:
            dest += i.offset;
            check_bounds(dest);
            mem[dest] = static_cast<uint8_t>(mem[dest] + i.arg);
            break;
        case Opcode::IN:
            dest += i.offset;
            check_bounds(dest);
            mem[dest] = read_char();
            break;
        case Opcode::OUT:
            dest += i.offset;
            check_bounds(dest);
            putchar(mem[dest]);
            break;
        case Opcode::JZ:
            if (mem[pointer] == 0) {
                ip = static_cast<size_t>(i.arg);
            }
            break;
        case Opcode::JNZ:
            if (mem[pointer] != 0) {
                ip = static_cast<size_t>(i.arg);
            }
            break;
        case Opcode::SET0:
            dest += i.offset;
            check_bounds(dest);
            mem[dest] = 0;
            break;
        case Opcode::SCAN:
            while (mem[pointer] != 0) {
                dest = pointer + i.arg;
                check_bounds(dest);
                pointer = dest;
            }
            break;
        case Opcode::MUL: {
            int src = pointer + i.offset;
            check_bounds(src);
            if (mem[src] != 0) {
                dest = pointer + i.arg;
                check_bounds(dest);
                mem[dest] =
                    static_cast<uint8_t>(mem[dest] + mem[src] * i.factor);
            }
            break;
        }
        case Opcode::NOP:
            break;
        }
#ifdef BENCHMARK
        instr_num += 1;
        counts[i.op]++;
#endif
    }

#ifdef BENCHMARK
    std::cout << "\nEnd of program\nInstructions: " << instr_num << "\n";
    for (auto c : counts) {
        std::cout << opcode_name(c.first) << " instructions: " << c.second
                  << "\n";
    }
#endif
}
