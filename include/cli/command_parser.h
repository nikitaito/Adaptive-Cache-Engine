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

#endif // COMMAND_PARSER_H