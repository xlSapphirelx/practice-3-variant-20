#pragma once

#include "instruction.h"

#include <filesystem>
#include <iosfwd>
#include <vector>

namespace uvm {

std::size_t write_machine_code(const std::filesystem::path& destination,
                               const std::vector<Instruction>& program, std::ostream* trace);

}
