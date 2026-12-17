#include <algorithm>
#include <cctype>
#include <charconv>
#include <system_error>
#include <vector>

#include "cli/command_parser.h"

using namespace std;
///////////////////////////////
const char* const WHITESPACE = " \t\r\n";

string toUpper(string s) {
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c) { return static_cast<char>(toupper(c)); });
    return s;
}

bool nextToken(const string& line, size_t& pos, string& token) {
    size_t begin = line.find_first_not_of(WHITESPACE, pos);
    if (begin == string::npos) {
        pos = line.size();
        return false;
    }
    size_t end = line.find_first_of(WHITESPACE, begin);
    if (end == string::npos) end = line.size();
    token = line.substr(begin, end - begin);
    pos = end;
    return true;
}

string restOfLine(const string& line, size_t pos) {
    size_t begin = line.find_first_not_of(WHITESPACE, pos);
    if (begin == string::npos) return "";
    size_t end = line.find_last_not_of(WHITESPACE);
    return line.substr(begin, end - begin + 1);
}

bool parseUnsigned(const string& text, uint64_t& out) {
    if (text.empty()) return false;
    if (!all_of(text.begin(), text.end(), [](unsigned char c) { return isdigit(c) != 0; })) {
        return false;
    }
    uint64_t number = 0;
    auto result = from_chars(text.data(), text.data() + text.size(), number);
    if (result.ec != errc() || result.ptr != text.data() + text.size()) return false;
    out = number;
    return true;
}

bool parsePositive(const string& text, size_t& out) {
    uint64_t number = 0;
    if (!parseUnsigned(text, number) || number == 0) return false;
    out = static_cast<size_t>(number);
    return true;
}

ParseResult fail(const string& message) {
    ParseResult r;
    r.ok = false;
    r.error = message;
    return r;
}

ParseResult success(const Command& command) {
    ParseResult r;
    r.ok = true;
    r.command = command;
    return r;
}

ParseResult parseMode(const vector<string>& args) {
    const string usage = "usage: MODE FIFO|LRU|ADAPTIVE [W E]";
    if (args.empty()) return fail(usage);

    Command c;
    c.type = CommandType::MODE;
    string name = toUpper(args[0]);

    if (name == "FIFO" || name == "LRU") {
        if (args.size() != 1) return fail("MODE " + name + " takes no extra arguments");
        c.mode = (name == "FIFO") ? Mode::FIFO : Mode::LRU;
        return success(c);
    }

    if (name == "ADAPTIVE") {
        c.mode = Mode::ADAPTIVE;
        if (args.size() == 1) return success(c);         
        if (args.size() != 3) return fail("MODE ADAPTIVE takes either no arguments or both W and E");

        AdaptiveParams params;
        if (!parsePositive(args[1], params.window)) {
            return fail("W must be a positive integer (got '" + args[1] + "')");
        }
        if (!parsePositive(args[2], params.interval)) {
            return fail("E must be a positive integer (got '" + args[2] + "')");
        }
        c.adaptive = params;
        return success(c);
    }

    return fail("unknown mode '" + args[0] + "' (valid: FIFO, LRU, ADAPTIVE)");
}

ParseResult parseWorkloadCommand(CommandType type, const string& name, const vector<string>& args) {
    if (args.empty() || args.size() > 2) {
        return fail("usage: " + name + " <workload> [length]");
    }
    Command c;
    c.type = type;
    c.workload = args[0];
    if (args.size() == 2) {
        size_t length = 0;
        if (!parsePositive(args[1], length)) {
            return fail("length must be a positive integer (got '" + args[1] + "')");
        }
        c.length = length;
    }
    return success(c);
}

ParseResult noArguments(CommandType type, const string& name, const vector<string>& args) {
    if (!args.empty()) return fail(name + " takes no arguments");
    Command c;
    c.type = type;
    return success(c);
}

ParseResult oneKey(CommandType type, const string& name, const vector<string>& args) {
    if (args.size() != 1) return fail("usage: " + name + " <key>");
    Command c;
    c.type = type;
    c.key = args[0];
    return success(c);
}
/////////////////////////////////////
