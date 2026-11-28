#include "interpreter.h"

#include "machine_code.h"

#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace uvm {
namespace {

using Word = std::uint32_t;
using Memory = std::unordered_map<Word, Word>;

struct State {
    Memory memory;
    std::vector<Word> stack;
};

Word pop(State& state) {
    if (state.stack.empty()) {
        throw std::runtime_error("stack underflow");
    }
    const auto value = state.stack.back();
    state.stack.pop_back();
    return value;
}

Word read_cell(const Memory& memory, Word address) {
    const auto cell = memory.find(address);
    return cell == memory.end() ? 0 : cell->second;
}

constexpr Word swap_bytes(Word value) {
    return ((value & 0x000000FFu) << 24) | ((value & 0x0000FF00u) << 8)
         | ((value & 0x00FF0000u) >> 8) | ((value & 0xFF000000u) >> 24);
}

Word indexed_address(Word base, Word offset) {
    if (base > std::numeric_limits<Word>::max() - offset) {
        throw std::runtime_error("base plus offset exceeds the memory address range");
    }
    return base + offset;
}

void execute(const Instruction& instruction, State& state) {
    switch (instruction.spec.opcode) {
    case Opcode::push:
        state.stack.push_back(instruction.operand);
        break;
    case Opcode::load: {
        const auto address = pop(state);
        state.stack.push_back(read_cell(state.memory, address));
        break;
    }
    case Opcode::store: {
        const auto value = pop(state);
        const auto address = pop(state);
        state.memory[address] = value;
        break;
    }
    case Opcode::bswap: {
        const auto value = pop(state);
        const auto base = pop(state);
        state.memory[indexed_address(base, instruction.operand)] = swap_bytes(value);
        break;
    }
    }
}

Memory execute_program(std::istream& input) {
    State state;
    std::size_t offset = 0;
    try {
        while (const auto instruction = read_instruction(input)) {
            execute(*instruction, state);
            offset += instruction->spec.byte_count();
        }
    } catch (const std::runtime_error& error) {
        throw std::runtime_error("at byte " + std::to_string(offset) + ": " + error.what());
    }
    return std::move(state.memory);
}

void write_dump(const std::filesystem::path& destination, const Memory& memory, AddressRange range) {
    std::ofstream output(destination, std::ios::binary);
    if (!output) {
        throw std::runtime_error("cannot open dump file '" + destination.u8string() + "'");
    }
    output << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<memory>\n";
    for (std::uint64_t address = range.first; address <= range.last; ++address) {
        output << "  <cell address=\"" << address << "\">" << read_cell(memory, static_cast<Word>(address))
               << "</cell>\n";
    }
    output << "</memory>\n";
    output.close();
    if (!output) {
        throw std::runtime_error("cannot write dump file '" + destination.u8string() + "'");
    }
}

}

void interpret(const std::filesystem::path& program, const std::filesystem::path& dump, AddressRange range) {
    if (range.first > range.last) {
        throw std::runtime_error("expected an increasing or single-address range");
    }
    std::ifstream input(program, std::ios::binary);
    if (!input) {
        throw std::runtime_error("cannot open machine code file '" + program.u8string() + "'");
    }
    const auto memory = execute_program(input);
    input.close();
    write_dump(dump, memory, range);
}

}
