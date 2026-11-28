#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace uvm {

enum class Opcode : std::uint8_t {
    push = 44,
    load = 107,
    store = 163,
    bswap = 182,
};

inline constexpr unsigned bits_per_byte = 8;

struct InstructionSpec {
    std::string_view name;
    Opcode opcode;
    unsigned operand_bits;

    constexpr std::uint32_t operand_limit() const {
        return (std::uint32_t{1} << operand_bits) - 1;
    }

    constexpr std::size_t byte_count() const {
        return 1 + (operand_bits + bits_per_byte - 1) / bits_per_byte;
    }
};

struct Instruction {
    const InstructionSpec& spec;
    std::uint32_t operand;
};

const InstructionSpec* find_instruction(std::string_view name);
const InstructionSpec* find_instruction(Opcode opcode);

}
