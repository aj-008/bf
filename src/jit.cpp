#include "jit.hpp"
#include "mappedregion.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <sys/mman.h>
#include <utility>

namespace {
class CodeBuffer {
  public:
    void emit(std::initializer_list<uint8_t> bytes) {
        code_.insert(code_.end(), bytes.begin(), bytes.end());
    }

    void emit32(int32_t value) {
        std::size_t pos = code_.size();
        code_.resize(pos + sizeof(int32_t));
        std::memcpy(code_.data() + pos, &value, sizeof(int32_t));
    }

    void patch32(std::size_t pos, int32_t value) {
        std::memcpy(code_.data() + pos, &value, sizeof(int32_t));
    }

    std::size_t size() const { return code_.size(); }
    const uint8_t *data() const { return code_.data(); }

  private:
    std::vector<uint8_t> code_;
};

CodeBuffer jit(const std::vector<Instruction> &in) {
    CodeBuffer buf{};
    std::vector<size_t> instr_offsets(in.size() + 1);
    std::vector<std::pair<size_t, int32_t>> forward_patches;
    // System V ABI: the tape pointer arrives in rdi and is kept in rbx,
    // which is callee-saved, so it is pushed here and popped before ret.
    // The syscalls only clobber rax, rcx and r11, which hold nothing live,
    // and there are no calls, so stack alignment doesn't matter.
    buf.emit({0x53});             // push rbx
    buf.emit({0x48, 0x89, 0xFB}); // mov rbx, rdi
    for (size_t idx = 0; idx < in.size(); ++idx) {
        const Instruction &i = in[idx];
        instr_offsets[idx] = buf.size();

        switch (i.op) {
        case Opcode::NOP:
            break;
        case Opcode::MOV:
            buf.emit({0x48, 0x81, 0xC3}); // add rbx, imm32
            buf.emit32(i.arg);
            break;
        case Opcode::ADD:
            buf.emit({0x80, 0x83}); // add byte [rbx+disp32], imm8
            buf.emit32(i.offset);
            buf.emit({static_cast<uint8_t>(i.arg)});
            break;
        case Opcode::IN:
            buf.emit({0x48, 0x8D, 0xB3}); // lea rsi, [rbx+disp32]
            buf.emit32(i.offset);
            buf.emit({0xC6, 0x06, 0x00});             // mov byte [rsi], 0
            buf.emit({0xB8, 0x00, 0x00, 0x00, 0x00}); // mov eax, 0 (read)
            buf.emit({0xBF, 0x00, 0x00, 0x00, 0x00}); // mov edi, 0 (stdin)
            buf.emit({0xBA, 0x01, 0x00, 0x00, 0x00}); // mov edx, 1
            buf.emit({0x0F, 0x05});                   // syscall
            break;
        case Opcode::OUT:
            buf.emit({0x48, 0x8D, 0xB3}); // lea rsi, [rbx+disp32]
            buf.emit32(i.offset);
            buf.emit({0xB8, 0x01, 0x00, 0x00, 0x00}); // mov eax, 1 (write)
            buf.emit({0xBF, 0x01, 0x00, 0x00, 0x00}); // mov edi, 1 (stdout)
            buf.emit({0xBA, 0x01, 0x00, 0x00, 0x00}); // mov edx, 1
            buf.emit({0x0F, 0x05});                   // syscall
            break;
        case Opcode::JZ: {
            buf.emit({0x80, 0x3B, 0x00}); // cmp byte [rbx], 0
            buf.emit({0x0F, 0x84});       // je rel32 (patched below)
            size_t patch_pos = buf.size();
            buf.emit32(0);
            forward_patches.push_back({patch_pos, i.arg});
            break;
        }
        case Opcode::JNZ: {
            buf.emit({0x80, 0x3B, 0x00}); // cmp byte [rbx], 0
            buf.emit({0x0F, 0x85});       // jne rel32
            size_t next_ip = buf.size() + 4;
            int32_t rel32 =
                static_cast<int32_t>(instr_offsets[i.arg + 1] - next_ip);
            buf.emit32(rel32);
            break;
        }
        case Opcode::SET0:
            buf.emit({0xC6, 0x83}); // mov byte [rbx+disp32], imm8
            buf.emit32(i.offset);
            buf.emit({0});
            break;
        case Opcode::SCAN:
            buf.emit({0x80, 0x3B, 0x00}); // cmp byte [rbx], 0
            buf.emit({0x74, 0x09});       // je +9 (past the jmp)
            buf.emit({0x48, 0x81, 0xC3}); // add rbx, imm32
            buf.emit32(i.arg);
            buf.emit({0xEB, 0xF2}); // jmp -14 (back to the cmp)
            break;
        case Opcode::MUL:
            buf.emit({0x0F, 0xB6, 0x83}); // movzx eax, byte [rbx+disp32]
            buf.emit32(i.offset);
            buf.emit({0x69, 0xC0}); // imul eax, eax, imm32
            buf.emit32(i.factor);
            buf.emit({0x00, 0x83}); // add byte [rbx+disp32], al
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
    buf.emit({0x5B}); // pop rbx
    buf.emit({0xC3}); // ret
    return buf;
}
} // namespace

void run_jit(const std::vector<Instruction> &instructions) {
    // The compiler keeps every access within MAX_OFFSET of a cell the
    // program really touches, and every MOV shorter than TAPE_SIZE +
    // MAX_OFFSET, so the slack and guard sizes follow from those limits
    constexpr size_t SLACK_SIZE = MAX_OFFSET;
    constexpr size_t GUARD_SIZE = 65536;
    static_assert(GUARD_SIZE >= TAPE_SIZE + MAX_OFFSET,
                  "a single MOV must not be able to jump over the guard");
    constexpr size_t TOTAL_SIZE =
        GUARD_SIZE + SLACK_SIZE + TAPE_SIZE + SLACK_SIZE + GUARD_SIZE;

    CodeBuffer program = jit(instructions);

    MappedRegion code(program.size());
    code.protect(0, program.size(), PROT_READ | PROT_WRITE);
    std::memcpy(code.data(), program.data(), program.size());
    code.protect(0, program.size(), PROT_READ | PROT_EXEC);

    MappedRegion tape(TOTAL_SIZE);
    tape.protect(GUARD_SIZE, SLACK_SIZE + TAPE_SIZE + SLACK_SIZE,
                 PROT_READ | PROT_WRITE);

    auto jitfunc = reinterpret_cast<void (*)(uint8_t *)>(code.data());
    jitfunc(tape.data() + GUARD_SIZE + SLACK_SIZE);
}
