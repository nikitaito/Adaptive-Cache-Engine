#include "workload/workload_io.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

bool hasWhitespace(const string& s) {
    for (char ch : s) {
        if (isspace(static_cast<unsigned char>(ch))) return true;
    }
    return false;
}

string upper(string s) {
    for (char& ch : s) ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    return s;
}

[[noreturn]] void fail(size_t lineNumber, const string& message) {
    throw runtime_error("line " + to_string(lineNumber) + ": " + message);
}

} // namespace

void WriteWorkload(ostream& out, const Workload& w, const string& header) {
    if (header.find('\n') != string::npos) {
        throw invalid_argument("workload header must be a single line");
    }
    if (!header.empty()) out << "# " << header << "\n";

    for (const Op& op : w) {
        if (op.key.empty() || hasWhitespace(op.key)) {
            throw invalid_argument("cannot write key '" + op.key + "' (empty or contains whitespace)");
        }
        switch (op.type) {
            case OpType::GET:
                out << "GET " << op.key << "\n";
                break;
            case OpType::PUT:
                if (op.value.empty() || op.value.find('\n') != string::npos) {
                    throw invalid_argument("cannot write the value of key '" + op.key + "' (empty or multi-line)");
                }
                out << "PUT " << op.key << " " << op.value << "\n";
                break;
            case OpType::REMOVE:
                out << "REMOVE " << op.key << "\n";
                break;
        }
    }
}

Workload ReadWorkload(istream& in) {
    Workload w;
    string line;
    size_t lineNumber = 0;

    while (getline(in, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();

        istringstream words(line);
        string name;
        if (!(words >> name) || name[0] == '#') continue;      // blank or comment

        string key;
        if (!(words >> key)) fail(lineNumber, "missing key after " + upper(name));

        Op op;
        op.key = key;
        string type = upper(name);

        if (type == "GET" || type == "REMOVE") {
            string extra;
            if (words >> extra) fail(lineNumber, type + " takes exactly one key");
            op.type = (type == "GET") ? OpType::GET : OpType::REMOVE;
        } else if (type == "PUT") {
            words >> ws;                                        // skip spaces before the value
            string value;
            getline(words, value);
            if (value.empty()) fail(lineNumber, "PUT needs a value");
            op.type = OpType::PUT;
            op.value = value;
        } else {
            fail(lineNumber, "unknown operation '" + name + "'");
        }
        w.push_back(op);
    }
    return w;
}

void SaveWorkload(const string& path, const Workload& w, const string& header) {
    ofstream file(path);
    if (!file) throw runtime_error("cannot write workload file '" + path + "'");
    WriteWorkload(file, w, header);
}

Workload LoadWorkload(const string& path) {
    ifstream file(path);
    if (!file) throw runtime_error("cannot open workload file '" + path + "'");
    return ReadWorkload(file);
}
