#include "vm.hpp"
#include <stdexcept>
#include <termios.h>
#include <unistd.h>

// #define BENCHMARK

#ifdef BENCHMARK
uint64_t instr_num = 0;
std::map<Opcode, uint64_t> counts{};

std::string opcodeName(Opcode op) {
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

constexpr int MAX_SIZE = 30000;
inline uint8_t mem[MAX_SIZE] = {};

static void checkBounds(int dest) {
    if (dest >= MAX_SIZE || dest < 0) {
        throw std::runtime_error("out of bounds access");
    } else {
        return;
    }
}

static char getUnbufferedChar() {
    termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    char c = 0;
    read(STDIN_FILENO, &c, 1);

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return c;
}

void run(const std::vector<Instruction> &instructions) {
    int pointer = 0;

    for (size_t ip = 0; ip < instructions.size(); ip++) {
        Instruction i = instructions[ip];
        int dest = pointer;
        switch (i.op) {
        case Opcode::MOV:
            dest += i.arg;
            checkBounds(dest);
            pointer = dest;
            break;
        case Opcode::ADD:
            dest += i.offset;
            checkBounds(dest);
            mem[dest] += i.arg;
            break;
        case Opcode::IN:
            dest += i.offset;
            checkBounds(dest);
            mem[dest] = static_cast<unsigned char>(getUnbufferedChar());
            break;
        case Opcode::OUT:
            dest += i.offset;
            checkBounds(dest);
            break;
        case Opcode::JZ:
            if (mem[pointer] == 0) {
                ip = i.arg;
            }
            break;
        case Opcode::JNZ:
            if (mem[pointer] != 0) {
                ip = i.arg;
            }
            break;
        case Opcode::SET0:
            dest += i.offset;
            checkBounds(dest);
            mem[dest] = 0;
            break;
        case Opcode::SCAN:
            while (mem[pointer] != 0) {
                dest = pointer + i.arg;
                checkBounds(dest);
                pointer = dest;
            }
            break;
        case Opcode::MUL: {
            int src = pointer + i.offset;
            checkBounds(src);
            if (mem[src] != 0) {
                dest = pointer + i.arg;
                checkBounds(dest);
                mem[dest] += mem[src] * i.factor;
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
        std::cout << opcodeName(c.first) << " instructions: " << c.second
                  << "\n";
    }
#endif
}
