#include "workload/generators.h"

#include <algorithm>
#include <stdexcept>

using namespace std;

namespace {

const uint64_t HOT_PERCENT = 80;      
const uint64_t NOISE_PERCENT = 10;   
const size_t COLD_POOL_FACTOR = 10;   
const uint64_t GET_PERCENT = 70;      // random sequence: share of GET
const uint64_t PUT_PERCENT = 25;      // random sequence: share of PUT (the rest is REMOVE)

void checkCapacity(size_t capacity) {
    if (capacity == 0) {
        throw invalid_argument("generator: capacity must be > 0");
    }
}

Op getOp(const string& key) {
    return Op{OpType::GET, key, ""};
}

string numbered(const string& prefix, uint64_t index) {
    return prefix + to_string(index);
}

string pickKey(Rng& rng, const string& prefix, size_t setSize, uint64_t percent, size_t coldPool) {
    if (rng.Next(100) < percent) {
        return numbered(prefix, rng.Next(setSize) + 1);
    }
    return numbered("C", rng.Next(coldPool) + 1);
}

} 

Rng::Rng(uint64_t seed) : engine(seed) {}

uint64_t Rng::Next(uint64_t n) {
    if (n == 0) {
        throw invalid_argument("Rng::Next: n must be > 0");
    }
    return engine() % n;
}

size_t HotSetSize(size_t capacity) {
    return (3 * capacity + 3) / 4;  
}

Workload MakeHotSet(const GenParams& p) {
    checkCapacity(p.capacity);
    Rng rng(p.seed);
    size_t hot = HotSetSize(p.capacity);
    size_t cold = COLD_POOL_FACTOR * p.capacity;

    Workload w;
    w.reserve(p.length);
    for (size_t i = 0; i < p.length; ++i) {
        w.push_back(getOp(pickKey(rng, "H", hot, HOT_PERCENT, cold)));
    }
    return w;
}

Workload MakeScan(const GenParams& p) {
    checkCapacity(p.capacity);
    Workload w;
    w.reserve(p.length);
    for (size_t i = 1; i <= p.length; ++i) {
        w.push_back(getOp(to_string(i)));
    }
    return w;
}

Workload MakeScanWithHotSet(const GenParams& p) {
    checkCapacity(p.capacity);
    size_t hot = HotSetSize(p.capacity);
    if (p.length <= 3 * hot) {
        throw invalid_argument("MakeScanWithHotSet: length must be > 3 * hot set size");
    }
    size_t scanLength = p.length - 3 * hot;

    Workload w;
    w.reserve(p.length);
    for (int round = 0; round < 2; ++round) {          
        for (size_t i = 1; i <= hot; ++i) w.push_back(getOp(numbered("H", i)));
    }
    for (size_t i = 1; i <= scanLength; ++i) {          
        w.push_back(getOp(to_string(i)));
    }
    for (size_t i = 1; i <= hot; ++i) {                  
        w.push_back(getOp(numbered("H", i)));
    }
    return w;
}

Workload MakeChangingHotSet(const GenParams& p) {
    checkCapacity(p.capacity);
    Rng rng(p.seed);
    size_t hot = HotSetSize(p.capacity);
    size_t cold = COLD_POOL_FACTOR * p.capacity;
    uint64_t setPercent = 100 - NOISE_PERCENT;

    size_t phase1 = p.length / 2;
    size_t tail = min(hot, p.length - phase1);
    size_t phase2 = p.length - phase1 - tail;

    Workload w;
    w.reserve(p.length);
    for (size_t i = 0; i < phase1; ++i) {
        w.push_back(getOp(pickKey(rng, "A", hot, setPercent, cold)));
    }
    for (size_t i = 0; i < phase2; ++i) {
        w.push_back(getOp(pickKey(rng, "B", hot, setPercent, cold)));
    }
    for (size_t i = 1; i <= tail; ++i) {                
        w.push_back(getOp(numbered("B", i)));
    }
    return w;
}

string LetterKey(size_t index) {
    string name;
    size_t n = index + 1;
    while (n > 0) {
        --n;
        name.insert(name.begin(), static_cast<char>('A' + n % 26));
        n /= 26;
    }
    return name;
}

size_t RandomKeyCount(size_t capacity) {
    return 2 * capacity;
}

Workload MakeRandomSequence(const GenParams& p) {
    checkCapacity(p.capacity);
    if (p.length > MAX_RANDOM_LENGTH) {
        throw invalid_argument("sequence length must be at most " + to_string(MAX_RANDOM_LENGTH));
    }

    Rng rng(p.seed);
    size_t keys = RandomKeyCount(p.capacity);

    Workload w;
    w.reserve(p.length);
    for (size_t i = 0; i < p.length; ++i) {
        uint64_t kind = rng.Next(100);
        string key = LetterKey(rng.Next(keys));

        if (kind < GET_PERCENT) {
            w.push_back(getOp(key));
        } else if (kind < GET_PERCENT + PUT_PERCENT) {
            w.push_back(Op{OpType::PUT, key, to_string(i + 1)});
        } else {
            w.push_back(Op{OpType::REMOVE, key, ""});
        }
    }
    return w;
}

bool IsWorkloadName(const string& name) {
    return name == "hotset" || name == "scan" || name == "scanhot" || name == "changing";
}

Workload MakeWorkload(const string& name, const GenParams& p) {
    if (name == "hotset")   
        return MakeHotSet(p);
    if (name == "scan")     
        return MakeScan(p);
    if (name == "scanhot")  
        return MakeScanWithHotSet(p);
    if (name == "changing") 
        return MakeChangingHotSet(p);
    
    
    throw invalid_argument("unknown workload '" + name + "'");
}