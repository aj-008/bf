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

// #define BENCHMARK

#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stack>
#include <stdint.h>
#include <string_view>
#include <sys/mman.h>
#include <termios.h>
#include <unistd.h>
#include <utility>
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

class CodeBuffer {
  public:
    void emit(std::initializer_list<uint8_t> bytes) {

        code_.insert(code_.end(), bytes.begin(), bytes.end());
    }

    void emit32(int32_t value) {
        size_t pos = code_.size();
        code_.resize(pos + sizeof(int32_t));
        std::memcpy(code_.data() + pos, &value, sizeof(int32_t));
    }

    void patch32(size_t pos, int32_t value) {
        std::memcpy(code_.data() + pos, &value, sizeof(int32_t));
    }

    size_t size() const { return code_.size(); }
    const uint8_t *data() const { return code_.data(); }

  private:
    std::vector<uint8_t> code_;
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

CodeBuffer jit(const std::vector<Instruction> &in) {
    CodeBuffer buf{};
    std::vector<size_t> instr_offsets(in.size() + 1);
    std::vector<std::pair<size_t, int32_t>> forward_patches;
    buf.emit({0x53});
    buf.emit({0x48, 0x89, 0xFB});
    for (size_t idx = 0; idx < in.size(); ++idx) {
        const Instruction &i = in[idx];
        instr_offsets[idx] = buf.size();

        switch (i.op) {
        case Opcode::NOP:
            break;
        case Opcode::MOV:
            buf.emit({0x48, 0x81, 0xC3});
            buf.emit32(i.arg);
            break;
        case Opcode::ADD:
            buf.emit({0x80, 0x83});
            buf.emit32(i.offset);
            buf.emit({static_cast<uint8_t>(i.arg)});
            break;
        case Opcode::IN:
            buf.emit({0x48, 0x8D, 0xB3});
            buf.emit32(i.offset);
            buf.emit({0xC6, 0x06, 0x00});
            buf.emit({0xB8, 0x00, 0x00, 0x00, 0x00, 0xBF, 0x00, 0x00, 0x00,
                      0x00, 0xBA, 0x01, 0x00, 0x00, 0x00, 0x0F, 0x05});
            break;
        case Opcode::OUT:
            buf.emit({0x48, 0x8D, 0xB3});
            buf.emit32(i.offset);
            buf.emit({0xB8, 0x01, 0x00, 0x00, 0x00, 0xBF, 0x01, 0x00, 0x00,
                      0x00, 0xBA, 0x01, 0x00, 0x00, 0x00, 0x0F, 0x05});
            break;
        case Opcode::JZ: {
            buf.emit({0x80, 0x3B, 0x00});
            buf.emit({0x0F, 0x84});
            size_t patch_pos = buf.size();
            buf.emit32(0);
            forward_patches.push_back({patch_pos, i.arg});
            break;
        }
        case Opcode::JNZ: {
            buf.emit({0x80, 0x3B, 0x00});
            buf.emit({0x0F, 0x85});
            size_t next_ip = buf.size() + 4;
            int32_t rel32 =
                static_cast<int32_t>(instr_offsets[i.arg + 1] - next_ip);
            buf.emit32(rel32);
            break;
        }
        case Opcode::SET0:
            buf.emit({0xC6, 0x83});
            buf.emit32(i.offset);
            buf.emit({0});
            break;
        case Opcode::SCAN:
            buf.emit({0x80, 0x3B, 0x00});
            buf.emit({0x74, 0x09});
            buf.emit({0x48, 0x81, 0xC3});
            buf.emit32(i.arg);
            buf.emit({0xEB, 0xF2});
            break;
        case Opcode::MUL:
            buf.emit({0x0F, 0xB6, 0x83});
            buf.emit32(i.offset);
            buf.emit({0x69, 0xC0});
            buf.emit32(i.factor);
            buf.emit({0x00, 0x83});
            buf.emit32(i.arg);
            break;
        }
    }
    instr_offsets[in.size()] = buf.size();

    for (auto [patch_pos, target_idx] : forward_patches) {
        size_t next_ip = patch_pos + 4;
        int32_t rel32 =
            static_cast<int32_t>(instr_offsets[target_idx + 1] - next_ip);
        buf.patch32(patch_pos, rel32);
    }
    buf.emit({0x5B, 0xC3});
    return buf;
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

    // run(instructions);

    // FOR JIT USE

    CodeBuffer program = jit(instructions);
    void *code = mmap(nullptr, program.size(), PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (code == MAP_FAILED)
        throw std::runtime_error("mmap failed");

    std::memcpy(code, program.data(), program.size());
    if (mprotect(code, program.size(), PROT_READ | PROT_EXEC) == -1) {
        munmap(code, program.size());
        throw std::runtime_error("mprotect failed");
    }

    auto jitfunc = reinterpret_cast<void (*)(uint8_t *)>(code);

    jitfunc(mem);
    munmap(code, program.size());

#ifdef BENCHMARK
    std::cout << "\nEnd of program\nInstructions: " << instr_num << "\n";
    for (auto c : counts) {
        std::cout << opcodeName(c.first) << " instructions: " << c.second
                  << "\n";
    }
#endif

    return EXIT_SUCCESS;
}
