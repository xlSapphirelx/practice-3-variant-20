#pragma once

#include "instruction.h"

#include <filesystem>
#include <iosfwd>
#include <vector>

namespace uvm {

std::vector<Instruction> read_assembly(const std::filesystem::path& source);
void write_fields(std::ostream& output, const std::vector<Instruction>& program);

}
