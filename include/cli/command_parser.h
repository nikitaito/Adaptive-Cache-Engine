#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "engine/cache_engine.h" 

enum class CommandType {
    NONE,     
    CREATE, PUT, GET, REMOVE, DISPLAY, STATS, MODE, CLEAR,
    SEED, REPLAY, COMPARE, EXIT
};


struct Command {
    CommandType type = CommandType::NONE;
    std::size_t capacity = 0;               
    std::string key;                          
    std::string value;                        
    Mode mode = Mode::FIFO;                    
    std::optional<AdaptiveParams> adaptive;    
    std::uint64_t seed = 0;                    
    std::string workload;                      
    std::optional<std::size_t> length;        
};

struct ParseResult {
    bool ok = false;
    Command command;       
    std::string error;     
};

class CommandParser
{
    public:
        static ParseResult Parse(const std::string& line);
};

#endif // COMMAND_PARSER_H