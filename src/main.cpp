/*
 * Brainfuck commands:
 *   >  move the pointer one cell right
 *   <  move the pointer one cell left
 *   +  increment the cell at the pointer
 *   -  decrement the cell at the pointer
 *   .  output the cell at the pointer as a byte
 *   ,  read one byte into the cell at the pointer (0 on EOF)
 *   [  if the cell is 0, jump past the matching ]
 *   ]  if the cell is nonzero, jump back past the matching [
 * Any other character is a comment.
 */

#include "bytecode.hpp"
#include "compiler.hpp"
#include "jit.hpp"
#include "vm.hpp"
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

int main(int argc, char *argv[]) {
    bool use_jit = false;
    const char *path = nullptr;

    for (int a = 1; a < argc; a++) {
        std::string_view arg = argv[a];
        if (arg == "--jit") {
            use_jit = true;
        } else if (arg.starts_with("-")) {
            std::cerr << "Error: Unknown flag " << arg << "\n";
            return EXIT_FAILURE;
        } else if (path == nullptr) {
            path = argv[a];
        } else {
            path = nullptr;
            break;
        }
    }
    if (path == nullptr) {
        std::cerr << "Usage: bf [--jit] file.bf\n";
        return EXIT_FAILURE;
    }

    std::ifstream file(path);
    if (!file) {
        std::cerr << "Error: Could not open " << path << "\n";
        return EXIT_FAILURE;
    }

    std::ostringstream buf;
    buf << file.rdbuf();
    std::string input = buf.str();

    try {
        std::vector<Instruction> instructions = compile(input);

        if (use_jit) {
            run_jit(instructions);
        } else {
            run_vm(instructions);
        }
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
