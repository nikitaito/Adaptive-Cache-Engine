#include <iostream>
#include <string>

#include "cli/repl.h"

int main(int argc, char* argv[]) {
    bool prompt = true;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--no-prompt") prompt = false;   
    }

    Repl repl;
    repl.Run(std::cin, std::cout, prompt);
    return 0;
}