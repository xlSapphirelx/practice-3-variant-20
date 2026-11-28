#include "assembler.h"
#include "machine_code.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

using Arguments = std::vector<std::filesystem::path>;

void print_help(std::ostream& output) {
    output << "Usage:\n"
           << "  uvm assemble <source.csv> <output.bin> [--test | --test-fields]\n"
           << "  uvm --help\n";
}

void assemble(const Arguments& args) {
    if (args.size() != 3 && args.size() != 4) {
        throw std::runtime_error("assemble requires source and output paths and an optional test mode");
    }
    const auto mode = args.size() == 4 ? args[3] : std::filesystem::path{};
    if (args.size() == 4 && mode != "--test" && mode != "--test-fields") {
        throw std::runtime_error("expected --test or --test-fields");
    }
    const auto program = uvm::read_assembly(args[1]);
    const auto bytes = uvm::write_machine_code(args[2], program, mode == "--test" ? &std::cout : nullptr);
    if (mode == "--test-fields") {
        uvm::write_fields(std::cout, program);
    }
    std::cout << "Binary size: " << bytes << " bytes\n";
}

int run(const Arguments& args) {
    if (args.size() == 1 && args.front() == "--help") {
        print_help(std::cout);
        return 0;
    }
    if (!args.empty() && args.front() == "assemble") {
        assemble(args);
        return 0;
    }
    print_help(std::cerr);
    return 1;
}

}

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
#else
int main(int argc, char* argv[]) {
#endif
    try {
        return run(Arguments(argv + 1, argv + argc));
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
