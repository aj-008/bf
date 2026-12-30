/*
 * 0: > is move pointer to right
 * 0: < is move pointer to left
 * 1: + is increment memory at pointer
 * 1: - is decrement memory at pointer
 * 2: . is output char signified by cell at pointer
 * 3: , is input char and store at pointer
 * 4: [ is jump past matching ] if cell at pointer is 0
 * 5: ] is jump back to matching [ if cell at pointer is nonzero
 * anything else is a comment
 */

#include "bytecode.hpp"
#include "compiler.hpp"
#include "jit.hpp"
#include "vm.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdint.h>
#include <string_view>
#include <sys/mman.h>
#include <vector>

int main(int argc, char *argv[]) {
    bool jitComp = false;
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: bf file.bf [--jit]\n";
        return EXIT_FAILURE;
    }
    if (argc == 3) {
        std::string_view flag = argv[2];
        if (flag == "--jit")
            jitComp = true;
        else {
            std::cerr << "Error: Unknown flag " << flag << "\n";
            return EXIT_FAILURE;
        }
    }
    std::fstream file(argv[1]);
    if (!file) {
        std::cerr << "Error: Could not open " << argv[1] << "\n";
        return EXIT_FAILURE;
    }

    std::ostringstream buf;
    buf << file.rdbuf();
    std::string input = buf.str();

    try {
        std::vector<Instruction> instructions = compile(input);

        if (jitComp) {
            runJit(instructions);
        } else {
            run(instructions);
        }
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
