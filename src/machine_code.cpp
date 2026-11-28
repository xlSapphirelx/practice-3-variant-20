#include "machine_code.h"

#include <array>
#include <fstream>
#include <stdexcept>

namespace uvm {
namespace {

constexpr std::size_t max_instruction_bytes = 3;
constexpr std::uint32_t byte_mask = 0xFF;
using Bytes = std::array<std::uint8_t, max_instruction_bytes>;

Bytes encode(const Instruction& instruction) {
    Bytes bytes{static_cast<std::uint8_t>(instruction.spec.opcode)};
    for (std::size_t index = 1; index < instruction.spec.byte_count(); ++index) {
        const auto shift = (index - 1) * bits_per_byte;
        bytes[index] = static_cast<std::uint8_t>((instruction.operand >> shift) & byte_mask);
    }
    return bytes;
}

void print_bytes(std::ostream& output, const Bytes& bytes, std::size_t count) {
    constexpr char hex[] = "0123456789ABCDEF";
    for (std::size_t index = 0; index < count; ++index) {
        if (index != 0) {
            output << ", ";
        }
        const auto byte = bytes[index];
        output << "0x" << hex[byte >> 4] << hex[byte & 0x0F];
    }
    output << '\n';
}

}

std::size_t write_machine_code(const std::filesystem::path& destination,
                               const std::vector<Instruction>& program, std::ostream* trace) {
    std::ofstream output(destination, std::ios::binary);
    if (!output) {
        throw std::runtime_error("cannot open output file '" + destination.u8string() + "'");
    }
    std::size_t total = 0;
    for (const auto& instruction : program) {
        const auto bytes = encode(instruction);
        const auto count = instruction.spec.byte_count();
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(count));
        if (trace) {
            print_bytes(*trace, bytes, count);
        }
        total += count;
    }
    output.close();
    if (!output) {
        throw std::runtime_error("cannot write output file '" + destination.u8string() + "'");
    }
    return total;
}

}
