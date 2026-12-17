#ifndef REPL_H
#define REPL_H

#include <cstdint>
#include <iostream>
#include <optional>

#include "cli/command_parser.h"
#include "engine/cache_engine.h"

class Repl
{
    private:
        std::optional<CacheEngine> engine;   
        std::uint64_t seed = 1;            
        bool Execute(const Command& command, std::ostream& out);

        void PrintDisplay(std::ostream& out) const;
        void PrintStats(std::ostream& out) const;

    public:
        void Run(std::istream& in, std::ostream& out, bool prompt = false);

        std::uint64_t GetSeed() const;
};

#endif // REPL_H