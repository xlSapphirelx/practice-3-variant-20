#include "instruction.h"

namespace uvm {
namespace {

constexpr InstructionSpec instruction_set[] = {
    {"push", Opcode::push, 11},
    {"load", Opcode::load, 0},
    {"store", Opcode::store, 0},
    {"bswap", Opcode::bswap, 7},
};

}

const InstructionSpec* find_instruction(std::string_view name) {
    for (const auto& spec : instruction_set) {
        if (spec.name == name) {
            return &spec;
        }
    }
    return nullptr;
}

const InstructionSpec* find_instruction(Opcode opcode) {
    for (const auto& spec : instruction_set) {
        if (spec.opcode == opcode) {
            return &spec;
        }
    }
    return nullptr;
}

}
