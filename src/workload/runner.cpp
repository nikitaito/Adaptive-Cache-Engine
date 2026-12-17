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


