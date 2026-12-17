#include "workload/runner.h"

#include <iomanip>
#include <sstream>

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

string hitRateText(const RunResult& r) {
    optional<double> rate = r.HitRate();
    if (!rate.has_value()) return "N/A";
    ostringstream text;
    text << fixed << setprecision(2) << *rate << "%";
    return text.str();
}

string pad(const string& text, size_t width) {
    if (text.size() >= width) return text;
    return text + string(width - text.size(), ' ');
}

} 

optional<double> RunResult::HitRate() const {
    size_t total = hits + misses;
    if (total == 0) return nullopt;
    return 100.0 * static_cast<double>(hits) / static_cast<double>(total);
}

RunResult RunWorkload(CacheEngine& engine, const Workload& w, const string& name) {
    Stats before = engine.GetState();

    for (const Op& op : w) {
        switch (op.type) {
            case OpType::GET:
                if (engine.Get(op.key).get_status != Get::HIT) {
                    engine.Put(op.key, "v" + op.key);        
                }
                break;
            case OpType::PUT:
                engine.Put(op.key, op.value);
                break;
            case OpType::REMOVE:
                engine.Remove(op.key);
                break;
        }
    }

    Stats after = engine.GetState();

    RunResult r;
    r.workload = name;
    r.policy = modeName(engine.GetMode());
    r.hits = after.hits - before.hits;
    r.misses = after.misses - before.misses;
    r.requests = r.hits + r.misses;
    r.evictions = after.evictions - before.evictions;
    if (engine.GetMode() == Mode::ADAPTIVE) {
        r.switches = after.switches - before.switches;
    }
    return r;
}

vector<RunResult> Compare(const Workload& w, size_t capacity, AdaptiveParams params, const string& name) {
    vector<RunResult> rows;

    CacheEngine fifo(capacity);                     
    rows.push_back(RunWorkload(fifo, w, name));

    CacheEngine lru(capacity);
    lru.SetMode(Mode::LRU);
    rows.push_back(RunWorkload(lru, w, name));

    CacheEngine adaptive(capacity);
    adaptive.SetMode(Mode::ADAPTIVE, params);       
    rows.push_back(RunWorkload(adaptive, w, name));

    return rows;
}

string FormatResults(const vector<RunResult>& rows) {
    const vector<string> header = {"Workload", "Policy", "Requests", "Hits", "Misses","Hit rate", "Evictions", "Switches"};

    vector<vector<string>> cells;
    for (const RunResult& r : rows) {
        cells.push_back({
            r.workload.empty() ? "-" : r.workload,
            r.policy,
            to_string(r.requests),
            to_string(r.hits),
            to_string(r.misses),
            hitRateText(r),
            to_string(r.evictions),
            r.switches.has_value() ? to_string(*r.switches) : "N/A"
        });
    }

    vector<size_t> width;
    for (const string& h : header) width.push_back(h.size());
    for (const auto& row : cells) {
        for (size_t i = 0; i < row.size(); ++i) {
            if (row[i].size() > width[i]) width[i] = row[i].size();
        }
    }

    const size_t last = header.size() - 1;
    ostringstream out;

    auto line = [&](const vector<string>& row) {
        for (size_t i = 0; i < row.size(); ++i) {
            if (i > 0) out << " | ";
            out << (i == last ? row[i] : pad(row[i], width[i]));
        }
        out << "\n";
    };

    line(header);
    for (size_t i = 0; i < header.size(); ++i) {
        if (i > 0) out << "+";
        size_t dashes = width[i] + (i > 0 ? 1 : 0) + (i < last ? 1 : 0);
        out << string(dashes, '-');
    }
    out << "\n";
    for (const auto& row : cells) line(row);

    return out.str();
}
