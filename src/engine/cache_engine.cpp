#include "engine/cache_engine.h"
#include <stdexcept>

using namespace std;

static unique_ptr<ICache> makeCache(Policy policy, size_t capacity) {
    switch (policy) {
        case Policy::FIFO: 
            return make_unique<FIFO>(capacity);
        case Policy::LRU:  
            return make_unique<LRU>(capacity);
        default:           
            throw invalid_argument("CacheEngine: unsupported policy");
    }
}

CacheEngine::CacheEngine(size_t capacity) : cap(capacity) {
    if (capacity == 0) {
        throw invalid_argument("CacheEngine: capacity must be > 0");
    }
    active_cache = makeCache(Policy::FIFO, cap);
}

void CacheEngine::SwitchPolicy(Policy next) {
    auto entries = active_cache->snapshot();
    auto fresh = makeCache(next, cap);
    for (const auto& entry : entries) {
        fresh->put(entry.first, entry.second);
    }
    active_cache = std::move(fresh);
}

void CacheEngine::SetMode(Mode m, optional<AdaptiveParams> p) {
    if (m == Mode::ADAPTIVE) {
        AdaptiveParams newParams = p.value_or(ADP_params);
        auto fresh = make_unique<AdaptiveController>(cap, newParams, active_cache->policy());
        ADP_params = newParams;
        controller = std::move(fresh);   
        mode = Mode::ADAPTIVE;
        return;
    }
    controller.reset();            
    Policy target = (m == Mode::FIFO) ? Policy::FIFO : Policy::LRU;
    if (active_cache->policy() != target) {
        SwitchPolicy(target);      
    }
    mode = m;
}

Mode CacheEngine::GetMode() const {
    return mode;
}

Policy CacheEngine::GetPolicy() const {
    return active_cache->policy();
}

GetResult CacheEngine::Get(const string& key) {
    GetResult result = active_cache->get(key);
    if (result.get_status == Get::HIT) ++stats.hits;
    else                               ++stats.misses;

    if (mode == Mode::ADAPTIVE) {
        controller->ReceiveGet(key);
        if (controller->Is_EvaluationTime()) {
            Policy best = controller->Evaluate();
            if (best != active_cache->policy()) {
                SwitchPolicy(best);
                ++stats.switches;
            }
        }
    }
    return result;
}

PutResult CacheEngine::Put(const string& key, const string& value) {
    PutResult result = active_cache->put(key, value);
    if (result.evictedKey.has_value()) ++stats.evictions;
    return result;
}

bool CacheEngine::Remove(const string& key) {
    return active_cache->remove(key);
}

void CacheEngine::Clear() {
    active_cache->clear();
}

Stats CacheEngine::GetState() const {
    return stats;
}

size_t CacheEngine::Capacity() const {
    return cap;
}

size_t CacheEngine::Size() const {
    return active_cache->size();
}

AdaptiveParams CacheEngine::adaptive_params() const {
    return ADP_params;
}

vector<pair<string, string>> CacheEngine::GetCacheData() const {
    return active_cache->snapshot();
}
