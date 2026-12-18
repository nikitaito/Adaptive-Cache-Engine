#include <algorithm>
#include <cctype>
#include <exception>
#include <iomanip>
#include <sstream>
#include <string>

#include "cli/repl.h"
#include "workload/generators.h"
#include "workload/runner.h"
#include "workload/workload_io.h"

using namespace std;

namespace {

string modeName(Mode m) {
    switch (m) {
        case Mode::FIFO:     return "FIFO";
        case Mode::LRU:      return "LRU";
        case Mode::ADAPTIVE: return "ADAPTIVE";
    }
    return "?";
}

string policyName(Policy p) {
    switch (p) {
        case Policy::FIFO: return "FIFO";
        case Policy::LRU:  return "LRU";
        case Policy::LFU:  return "LFU";
    }
    return "?";
}

string hitRateText(const Stats& s) {
    size_t total = s.hits + s.misses;
    if (total == 0) return "N/A";                    // no GET has been executed yet
    ostringstream text;
    text << fixed << setprecision(2) << (100.0 * static_cast<double>(s.hits) / static_cast<double>(total)) << "%";
    return text.str();
}

const size_t DEFAULT_LENGTH = 2000;

// REPLAY / COMPARE argument: a generator name (hotset, scan, scanhot, changing)
// or the path of a workload file. `length` shortens a file or sets the generator length.
Workload buildWorkload(const Command& c, size_t capacity, uint64_t seed) {
    string lower = c.workload;
    transform(lower.begin(), lower.end(), lower.begin(),
              [](unsigned char ch) { return static_cast<char>(tolower(ch)); });

    if (IsWorkloadName(lower)) {
        GenParams p;
        p.capacity = capacity;
        p.length = c.length.value_or(DEFAULT_LENGTH);
        p.seed = seed;
        return MakeWorkload(lower, p);
    }

    Workload w = LoadWorkload(c.workload);
    if (c.length.has_value() && *c.length < w.size()) {
        w.erase(w.begin() + static_cast<Workload::difference_type>(*c.length), w.end());
    }
    return w;
}

const char* const NO_CACHE_MESSAGE = "ERROR: no cache. Use CREATE <capacity> first\n";
const char* const NO_SEQUENCE_MESSAGE = "ERROR: no sequence. Use SEED <length> first\n";

// REPLAY / COMPARE without a name use the sequence made by SEED.
// Returns false (and prints nothing) when there is no such sequence.
bool chooseWorkload(const Command& c, size_t capacity, uint64_t seed, const Workload& sequence,
                    Workload& w, string& name) {
    if (c.workload.empty()) {
        if (sequence.empty()) return false;
        w = sequence;
        name = "sequence";
        return true;
    }
    w = buildWorkload(c, capacity, seed);
    name = c.workload;
    return true;
}

} // namespace

uint64_t Repl::GetSeed() const {
    return seed;
}

void Repl::Run(istream& in, ostream& out, bool prompt) {
    string line;
    while (true) {
        if (prompt) out << "cache> " << flush;
        if (!getline(in, line)) {
            if (prompt) out << "\n";
            break;                                   // end of input
        }

        ParseResult parsed = CommandParser::Parse(line);
        if (!parsed.ok) {
            out << "ERROR: " << parsed.error << "\n";
            continue;
        }

        try {
            if (!Execute(parsed.command, out)) break;   // EXIT
        } catch (const exception& e) {
            out << "ERROR: " << e.what() << "\n";
        }
    }
}

bool Repl::Execute(const Command& c, ostream& out) {
    // Commands that work without a cache.
    switch (c.type) {
        case CommandType::NONE:
            return true;
        case CommandType::EXIT:
            return false;
        case CommandType::CREATE:
            engine.emplace(c.capacity);              // new empty cache, stats back to zero
            out << "OK  (capacity " << c.capacity << ")\n";
            return true;
        case CommandType::SAVE:
            if (sequence.empty()) {
                out << NO_SEQUENCE_MESSAGE;
                return true;
            }
            SaveWorkload(c.path, sequence, sequenceHeader);
            out << "OK  (saved " << sequence.size() << " requests to " << c.path << ")\n";
            return true;
        default:
            break;
    }

    if (!engine.has_value()) {
        out << NO_CACHE_MESSAGE;
        return true;
    }
    CacheEngine& e = *engine;

    switch (c.type) {
        case CommandType::PUT: {
            PutResult r = e.Put(c.key, c.value);
            out << "OK";
            if (r.evictedKey.has_value()) out << "  (evicted " << *r.evictedKey << ")";
            out << "\n";
            break;
        }
        case CommandType::GET: {
            GetResult r = e.Get(c.key);
            if (r.get_status == Get::HIT) out << "HIT: " << r.value.value_or("") << "\n";
            else                          out << "MISS: key not found\n";
            break;
        }
        case CommandType::REMOVE:
            if (e.Remove(c.key)) out << "REMOVED: " << c.key << "\n";
            else                 out << "NOT PRESENT (no change)\n";
            break;
        case CommandType::DISPLAY:
            PrintDisplay(out);
            break;
        case CommandType::STATS:
            PrintStats(out);
            break;
        case CommandType::MODE:
            e.SetMode(c.mode, c.adaptive);
            out << "OK  (mode " << modeName(c.mode) << ")\n";
            break;
        case CommandType::CLEAR:
            e.Clear();
            out << "OK\n";
            break;
        case CommandType::SEED: {
            GenParams p;
            p.capacity = e.Capacity();
            p.length = c.length.value();
            p.seed = c.seed.value_or(seed);
            Workload generated = MakeRandomSequence(p);          // may throw (length too big)

            sequence = generated;
            seed = p.seed;
            sequenceHeader = "type=random capacity=" + to_string(p.capacity) +
                             " length=" + to_string(p.length) + " seed=" + to_string(p.seed);
            out << "OK  (generated " << p.length << " random requests, keys A.."
                << LetterKey(RandomKeyCount(p.capacity) - 1) << ", seed " << seed << ")\n";
            break;
        }
        case CommandType::REPLAY: {
            Workload w;
            string name;
            if (!chooseWorkload(c, e.Capacity(), seed, sequence, w, name)) {
                out << NO_SEQUENCE_MESSAGE;
                break;
            }
            out << FormatResults({RunWorkload(e, w, name)});          // runs on the current cache
            break;
        }
        case CommandType::COMPARE: {
            Workload w;
            string name;
            if (!chooseWorkload(c, e.Capacity(), seed, sequence, w, name)) {
                out << NO_SEQUENCE_MESSAGE;
                break;
            }
            out << FormatResults(Compare(w, e.Capacity(), e.adaptive_params(), name));   // fresh caches
            break;
        }
        default:
            break;
    }
    return true;
}

void Repl::PrintDisplay(ostream& out) const {
    const CacheEngine& e = *engine;

    string label = modeName(e.GetMode());
    if (e.GetMode() == Mode::ADAPTIVE) label += ": " + policyName(e.GetPolicy());

    // snapshot order is oldest -> newest, which is exactly "least recently used -> most
    // recently used" for LRU and "oldest -> newest" for FIFO.
    if (e.GetPolicy() == Policy::LRU) out << "[" << label << "] least recently used -> most recently used\n";
    else                              out << "[" << label << "] oldest -> newest\n";

    auto entries = e.GetCacheData();
    if (entries.empty()) {
        out << "  (empty)\n";
    } else {
        out << "  ";
        for (size_t i = 0; i < entries.size(); ++i) {
            if (i > 0) out << ", ";
            out << entries[i].first << "=" << entries[i].second;
        }
        out << "\n";
    }
    out << "  size " << e.Size() << "/" << e.Capacity() << "\n";
}

void Repl::PrintStats(ostream& out) const {
    const CacheEngine& e = *engine;
    Stats s = e.GetState();

    out << "Mode: " << modeName(e.GetMode());
    if (e.GetMode() == Mode::ADAPTIVE) out << " (active: " << policyName(e.GetPolicy()) << ")";
    out << "\n";
    out << "Capacity: " << e.Capacity() << "  Size: " << e.Size() << "\n";
    out << "Hits: " << s.hits << "  Misses: " << s.misses << "  Hit rate: " << hitRateText(s) << "\n";
    out << "Evictions: " << s.evictions << "\n";

    // Switches only make sense for ADAPTIVE; show N/A until it has been used.
    if (e.GetMode() == Mode::ADAPTIVE || s.switches > 0) {
        out << "Switches: " << s.switches << "\n";
    } else {
        out << "Switches: N/A\n";
    }
    if (e.GetMode() == Mode::ADAPTIVE) {
        out << "Window W=" << e.adaptive_params().window << "  Interval E=" << e.adaptive_params().interval << "\n";
    }
}