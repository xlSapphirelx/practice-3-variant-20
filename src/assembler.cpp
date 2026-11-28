#include "assembler.h"

#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>

namespace uvm {
namespace {

std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

std::uint32_t parse_operand(std::string_view text, const InstructionSpec& spec) {
    if (spec.operand_bits == 0) {
        if (!text.empty()) {
            throw std::runtime_error(std::string(spec.name) + " requires an empty operand");
        }
        return 0;
    }
    if (text.empty()) {
        throw std::runtime_error("missing operand for " + std::string(spec.name));
    }
    std::uint32_t operand = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, operand);
    if (result.ec != std::errc{} || result.ptr != end || operand > spec.operand_limit()) {
        throw std::runtime_error("expected an integer in 0.." + std::to_string(spec.operand_limit()));
    }
    return operand;
}

Instruction parse_instruction(std::string_view record) {
    const auto separator = record.find(',');
    if (separator == std::string_view::npos || record.find(',', separator + 1) != std::string_view::npos) {
        throw std::runtime_error("expected two CSV fields: operation,operand");
    }
    const auto name = trim(record.substr(0, separator));
    const auto* spec = find_instruction(name);
    if (!spec) {
        throw std::runtime_error("unknown operation '" + std::string(name) + "'");
    }
    return {*spec, parse_operand(trim(record.substr(separator + 1)), *spec)};
}

}

std::vector<Instruction> read_assembly(const std::filesystem::path& source) {
    std::ifstream input(source, std::ios::binary);
    if (!input) {
        throw std::runtime_error("cannot open source file '" + source.u8string() + "'");
    }
    constexpr std::string_view utf8_bom = "\xEF\xBB\xBF";
    std::vector<Instruction> program;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        std::string_view record = line;
        if (line_number == 1 && record.substr(0, utf8_bom.size()) == utf8_bom) {
            record.remove_prefix(utf8_bom.size());
        }
        if (trim(record).empty()) {
            continue;
        }
        try {
            program.push_back(parse_instruction(record));
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(source.u8string() + ":" + std::to_string(line_number) + ": " + error.what());
        }
    }
    if (!input.eof() || input.bad()) {
        throw std::runtime_error("cannot read source file '" + source.u8string() + "'");
    }
    if (program.empty()) {
        throw std::runtime_error("source file must contain at least one instruction");
    }
    return program;
}

void write_fields(std::ostream& output, const std::vector<Instruction>& program) {
    for (const auto& instruction : program) {
        output << "A=" << static_cast<unsigned>(instruction.spec.opcode);
        if (instruction.spec.operand_bits != 0) {
            output << ", B=" << instruction.operand;
        }
        output << '\n';
    }
}

}
