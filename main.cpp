/*
 * 0: > is move pointer to right
 * 0: < is move pointer to left
 * 1: + is increment memory at pointer
 * 1: - is decrement memory at pointer
 * 2: . is output char signified by cell at pointer
 * 3: , is input char and store at pointer
 * 4: [ is jump past matching ] if cell at pointer is 0
 * 5: ] is jump back to matching [ if cell at pointer is nonzero
 * anything else is a comment
 */

#define BENCHMARK

#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stack>
#include <stdint.h>
#include <string_view>
#include <termios.h>
#include <unistd.h>
#include <vector>

// Choose to specify the underlying type of Opcode to
// minimize the size of the Instruction struct
enum class Opcode : uint8_t {
    NOP,
    MOV,
    ADD,
    IN,
    OUT,
    JZ,
    JNZ,
    SET0,
    SCAN,
    MUL,
};

// Choice of order here is 1B, 2B, 4B,
// keeping sizeof(Instruction) at 8B w/ 1B padding after op
struct Instruction {
    Opcode op = Opcode::NOP;
    uint8_t factor{};
    int16_t offset{};
    int32_t arg{};
};

constexpr int MAX_SIZE = 30000;

inline uint8_t mem[MAX_SIZE] = {};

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

char getUnbufferedChar() {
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
                std::cerr << "Error: Unmatched brackets\n";
                std::abort();
            }
            int open = brackets.top();
            brackets.pop();
            program[i].arg = open;
            program[open].arg = i;
        }
    }
    if (!brackets.empty()) {
        std::cerr << "Error: Unmatched brackets\n";
        std::abort();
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

std::vector<Instruction> compile(std::string_view in) {
    std::vector<Instruction> program = pass_condense(in);
    program = pass_clear_loops(program);
    program = pass_clear_multiply(program);
    program = pass_offsets(program);
    pass_link_brackets(program);

    return program;
}

bool checkBounds(int dest) {
    if (dest >= MAX_SIZE) {
        std::cerr << "Error: End of memory reached\n";
        return false;
    } else if (dest < 0) {
        std::cerr << "Error: Attempt to decrement 0 pointer\n";
        return false;
    } else {
        return true;
    }
}

void run(const std::vector<Instruction> &instructions) {

    int pointer = 0;

    for (size_t ip = 0; ip < instructions.size(); ip++) {
        Instruction i = instructions[ip];
        int dest = pointer;
        switch (i.op) {
        case Opcode::MOV:
            dest += i.arg;
            if (checkBounds(dest))
                pointer = dest;
            else
                std::abort();
            break;
        case Opcode::ADD:
            dest += i.offset;
            if (checkBounds(dest))
                mem[dest] += i.arg;
            else
                std::abort();
            break;
        case Opcode::IN:
            dest += i.offset;
            if (checkBounds(dest))
                mem[dest] = static_cast<unsigned char>(getUnbufferedChar());
            else
                std::abort();
            break;
        case Opcode::OUT:
            dest += i.offset;
            if (checkBounds(dest))
                std::cout << static_cast<unsigned char>(mem[dest]);
            else
                std::abort();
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
            if (checkBounds(dest))
                mem[dest] = 0;
            else
                std::abort();
            break;
        case Opcode::SCAN:
            while (mem[pointer] != 0) {
                dest = pointer + i.arg;
                if (checkBounds(dest))
                    pointer = dest;
                else
                    std::abort();
            }
            break;
        case Opcode::MUL: {
            int src = pointer + i.offset;
            if (!checkBounds(src))
                std::abort();
            if (mem[src] != 0) {
                dest = pointer + i.arg;
                if (!checkBounds(dest))
                    std::abort();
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
}

int main(int argc, char **argv) {
    std::ifstream file;
    if (argc == 2) {
        file.open(argv[1]);
        if (!file) {
            std::cerr << "Error: Could not open " << argv[1] << "\n";
            return EXIT_FAILURE;
        }
    } else if (argc != 2) {
        std::cerr << "Usage: [EXE] file.bf\n";
        return EXIT_FAILURE;
    }

    std::ostringstream buf;
    buf << file.rdbuf();
    std::string input = buf.str();

    std::vector<Instruction> instructions = compile(input);

    run(instructions);

#ifdef BENCHMARK
    std::cout << "\nEnd of program\nInstructions: " << instr_num << "\n";
    for (auto c : counts) {
        std::cout << opcodeName(c.first) << " instructions: " << c.second
                  << "\n";
    }
#endif

    return EXIT_SUCCESS;
}
