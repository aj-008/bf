#pragma once

#include <cstddef>
#include <cstdint>

// Number of cells on the tape
constexpr std::size_t TAPE_SIZE = 32768;

// Largest distance an instruction may reach from the current pointer
// The JIT's slack regions are this size
constexpr int MAX_OFFSET = 4096;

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

// Field meaning depends on the opcode:
//   MOV, SCAN       arg = pointer delta
//   ADD             offset = target cell, arg = value to add
//   SET0, IN, OUT   offset = target cell
//   JZ, JNZ         arg = index of the matching bracket
//   MUL             offset = source cell, arg = destination cell,
//                   factor = multiplier (dest += src * factor)
// All offsets are relative to the current pointer
struct Instruction {
    Opcode op = Opcode::NOP;
    uint8_t factor{};
    int16_t offset{};
    int32_t arg{};
};
