#pragma once

#include <cstdint>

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

struct Instruction {
    Opcode op = Opcode::NOP;
    uint8_t factor{};
    int16_t offset{};
    int32_t arg{};
};
